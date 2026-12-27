// SPDX-License-Identifier: Apache-2.0
package org.lineageos.f21.ims;

import android.content.ContentResolver;
import android.content.Context;
import android.database.ContentObserver;
import android.hardware.radio.V1_0.RadioResponseInfo;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.RemoteException;
import android.provider.Settings;
import android.telephony.SubscriptionManager;
import android.telephony.TelephonyManager;
import android.util.Log;
import java.util.ArrayList;
import java.util.Arrays;
import vendor.mediatek.hardware.mtkradioex.V2_0.IAssistRadioResponse;
import vendor.mediatek.hardware.mtkradioex.V2_0.IMtkRadioEx;

/** Mirror the single SIM's data preferences on the F21 assist radio endpoint. */
public final class DataAssist extends IAssistRadioResponse.Stub {
    private static final String TAG = "F21DataAssist";
    private static final int KEEP = -2;
    private final Handler handler;
    private final Context context;
    private int serial;
    private int retries;
    private final Runnable sync = this::send;

    public static void start(Context app) {
        HandlerThread thread = new HandlerThread(TAG);
        thread.start();
        Handler handler = new Handler(thread.getLooper());
        handler.post(() -> new DataAssist(app, handler).observe());
    }

    private DataAssist(Context app, Handler handler) {
        this.context = app;
        this.handler = handler;
    }

    private void observe() {
        context.getSystemService(SubscriptionManager.class).addOnSubscriptionsChangedListener(
                handler::post, new SubscriptionManager.OnSubscriptionsChangedListener() {
                    @Override public void onSubscriptionsChanged() {
                        schedule();
                    }
                });
        ContentObserver observer = new ContentObserver(handler) {
            @Override public void onChange(boolean selfChange) {
                schedule();
            }
        };
        for (String key : new String[]{"mobile_data", "data_roaming", "multi_sim_data_call"}) {
            context.getContentResolver().registerContentObserver(
                    Settings.Global.getUriFor(key), false, observer);
        }
        schedule();
    }

    private void schedule() {
        retries = 0;
        handler.removeCallbacks(sync);
        handler.postDelayed(sync, 250);
    }

    private void send() {
        try {
            int sub = SubscriptionManager.getDefaultDataSubscriptionId();
            if (!SubscriptionManager.isValidSubscriptionId(sub)) return;
            int slot = SubscriptionManager.getSlotIndex(sub);
            if (slot == SubscriptionManager.INVALID_SIM_SLOT_INDEX) {
                // A subscription service outage can hide the slot mapping.
                // Recheck the current selection before sending either request.
                retry();
                return;
            }
            if (slot != 0) return;
            TelephonyManager phone = context.getSystemService(TelephonyManager.class)
                    .createForSubscriptionId(sub);
            ContentResolver cr = context.getContentResolver();
            int domestic = Settings.Global.getInt(cr, "domestic_data_roaming" + sub, 0);
            int international = Settings.Global.getInt(cr, "international_data_roaming" + sub, 0);
            IMtkRadioEx radio = IMtkRadioEx.getService("mtkAssist1", false);
            if (radio == null) throw new IllegalStateException();
            radio.setResponseFunctionsAssist(this);
            // isDataEnabled() maps unavailable telephony to false. Let send() retry.
            boolean userData = phone.isDataEnabledForReason(
                    TelephonyManager.DATA_ENABLED_REASON_USER);
            // F21 USA 6.1.3 MtkTelephonyAssist sends preferences before the slot.
            radio.syncDataSettingsToMd(++serial, new ArrayList<>(Arrays.asList(
                    userData ? 1 : 0, phone.isDataRoamingEnabled() ? 1 : 0,
                    KEEP, domestic == 1 ? 1 : 0, international == 1 ? 1 : 0)));
            radio.syncDataSettingsToMd(++serial, new ArrayList<>(Arrays.asList(
                    KEEP, KEEP, 0, KEEP, KEEP)));
            Log.i(TAG, "Sent data settings and slot through request " + serial);
        } catch (RemoteException | RuntimeException e) {
            Log.w(TAG, "Data sync unavailable: " + e.getClass().getSimpleName());
            retry();
        }
    }

    private void retry() {
        if (++retries <= 6) handler.postDelayed(sync, 2000);
    }

    @Override public void syncDataSettingsToMdResponse(RadioResponseInfo info) {
        Log.i(TAG, "Data sync response " + info.serial + " error " + info.error);
    }

    @Override public void setFdModeResponse(RadioResponseInfo info) {
        Log.w(TAG, "Unexpected fast dormancy response " + info.serial);
    }
}

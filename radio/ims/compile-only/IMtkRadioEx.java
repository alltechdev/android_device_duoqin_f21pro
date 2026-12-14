// SPDX-License-Identifier: Apache-2.0
// Compile only. The pinned IMS APK supplies the actual HIDL interfaces.
package vendor.mediatek.hardware.mtkradioex.V2_0;

import android.os.RemoteException;
import java.util.ArrayList;

public interface IMtkRadioEx {
    static IMtkRadioEx getService(String name, boolean retry) throws RemoteException {
        throw new AssertionError();
    }
    void setResponseFunctionsAssist(IAssistRadioResponse response) throws RemoteException;
    void syncDataSettingsToMd(int serial, ArrayList<Integer> settings) throws RemoteException;
}

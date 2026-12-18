/*
 * Copyright (C) 2013 The Android Open Source Project
 * Copyright (C) 2023 The LineageOS Project 
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License
 */

package com.android.incallui;

import android.telephony.PhoneNumberUtils;

import com.android.incallui.DialpadPresenter.DialpadUi;
import com.android.incallui.baseui.Presenter;
import com.android.incallui.baseui.Ui;
import com.android.incallui.call.CallList;
import com.android.incallui.call.DialerCall;
import com.android.incallui.call.TelecomAdapter;

/** Logic for call buttons. */
public class DialpadPresenter extends Presenter<DialpadUi>
    implements InCallPresenter.InCallStateListener {

  private DialerCall call;
  private String playingCallId;
  private Object playingSource;

  @Override
  public void onUiReady(DialpadUi ui) {
    super.onUiReady(ui);
    InCallPresenter.getInstance().addListener(this);
    call = CallList.getInstance().getOutgoingOrActive();
  }

  @Override
  public void onUiUnready(DialpadUi ui) {
    call = null;
    stopDtmf();
    super.onUiUnready(ui);
    InCallPresenter.getInstance().removeListener(this);
  }

  @Override
  public void onStateChange(
      InCallPresenter.InCallState oldState,
      InCallPresenter.InCallState newState,
      CallList callList) {
    DialerCall next = callList.getOutgoingOrActive();
    if (call != next) {
      stopDtmf();
    }
    call = next;
    Log.d(this, "DialpadPresenter mCall = " + call);
  }

  /**
   * Processes the specified digit as a DTMF key, by playing the appropriate DTMF tone, and
   * appending the digit to the EditText field that displays the DTMF digits sent so far.
   */
  public final void processDtmf(char c) {
    processDtmf(c, new Object());
  }

  /** A source is a dialpad button or a token for one hardware key press. */
  void processDtmf(char c, Object source) {
    DialpadUi ui = getUi();
    if (!PhoneNumberUtils.is12Key(c) || call == null || ui == null || source == null
        || source == playingSource) {
      return;
    }

    // Call.playDtmfTone requires a matching stop before the next play.
    stopDtmf();
    playingSource = source;
    playingCallId = call.getId();
    TelecomAdapter.getInstance().playDtmfTone(playingCallId, c);
    ui.appendDigitsToField(c);
  }

  void stopDtmf(Object source) {
    if (source == playingSource) {
      stopDtmf();
    }
  }

  /** Stops the local tone based on the phone type. */
  public void stopDtmf() {
    if (playingCallId != null) {
      String owner = playingCallId;
      playingCallId = null;
      playingSource = null;
      TelecomAdapter.getInstance().stopDtmfTone(owner);
    }
  }

  public interface DialpadUi extends Ui {

    void appendDigitsToField(char digit);
  }
}

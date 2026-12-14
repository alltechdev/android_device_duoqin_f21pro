// SPDX-License-Identifier: Apache-2.0
package vendor.mediatek.hardware.mtkradioex.V2_0;

import android.hardware.radio.V1_0.RadioResponseInfo;

public interface IAssistRadioResponse {
    abstract class Stub implements IAssistRadioResponse {}
    void syncDataSettingsToMdResponse(RadioResponseInfo info);
    void setFdModeResponse(RadioResponseInfo info);
}

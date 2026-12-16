# SPDX-License-Identifier: Apache-2.0
from extract_utils.fixups_blob import blob_fixup

audio_fixups = {
    'vendor/lib/hw/audio.primary.mt6761.so': blob_fixup().add_needed('libf21_audio_compat.so'),
    'vendor/lib/libnvram.so': blob_fixup().add_needed('libf21_audio_compat.so'),
    'vendor/lib/libspeech_enh_lib.so': blob_fixup().fix_soname(),
}

# The stock SCO microphone advertises an output mask. Android 17 rejects
# the entire audio port list when a connected headset exposes this input.
for policy in ('audio_policy_configuration.xml',
               'audio_policy_configuration_bluetooth_legacy_hal.xml'):
    audio_fixups['vendor/etc/' + policy] = blob_fixup().regex_replace(
        r'(<devicePort [^>]*type="AUDIO_DEVICE_IN_BLUETOOTH_SCO_HEADSET"[^>]*>'
        r'\s*<profile [^>]*channelMasks=")AUDIO_CHANNEL_OUT_STEREO"',
        r'\1AUDIO_CHANNEL_IN_MONO"',
    )

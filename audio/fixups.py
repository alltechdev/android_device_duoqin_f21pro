# SPDX-License-Identifier: Apache-2.0
from extract_utils.fixups_blob import blob_fixup

audio_fixups = {
    'vendor/lib/hw/audio.primary.mt6761.so': blob_fixup().add_needed('libf21_audio_compat.so'),
    'vendor/lib/libnvram.so': blob_fixup().add_needed('libf21_audio_compat.so'),
    'vendor/lib/libspeech_enh_lib.so': blob_fixup().fix_soname(),
}

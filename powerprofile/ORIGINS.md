# F21 Pro power profile

The [power profile](res/xml/power_profile.xml) comes from
[LineageOS frameworks/base at abe81da4adf8515555ddc06716df3518fe88a22d](https://github.com/LineageOS/android_frameworks_base/blob/abe81da4adf8515555ddc06716df3518fe88a22d/core/res/res/xml/power_profile.xml).
Copyright 2009, The Android Open Source Project. The original Apache 2.0
header and [framework resource notice](NOTICE) are retained. The original
XML has SHA-256 bff69dcc31173345850282cafb44b0c7ca662681f28ab69386c31bd6b0a9b013.

The F21 Pro uses 2,220 mAh as the startup fallback for battery capacity.
This rounds a stock power-management estimate of 2,219.9 mAh and agrees
within 3 mAh with the observed full charge on both F21 Pro storage variants.
BatteryStats may subsequently use learned or gauge-derived estimates.
The overlay leaves all other profile values at the upstream defaults.
The gauge driver and charging policy are unchanged.

Android selects the whole XML file. Compare future upstream revisions
before refreshing this copy and preserve all unrelated changes.

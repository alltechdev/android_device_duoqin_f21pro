# F21 Pro vibrator

The AIDL v2 service adapts the [LineageOS legacy vibrator service](https://github.com/LineageOS/android_hardware_lineage_interfaces/tree/17defbdde35213d2fe2cb64815b128b0b690b10f/vibrator/aidl-legacy).
The F21 backend uses Linux [regulator-haptic](https://github.com/alltechdev/android_kernel_duoqin_mt6761-ack/blob/android17-6.18/drivers/input/misc/regulator-haptic.c)
through evdev. The [Android input implementation](https://github.com/LineageOS/android_frameworks_native/blob/2366c0f273df2d37a667e96c1c267d3459bf4568/services/inputflinger/reader/EventHub.cpp#L1812)
informed the force-feedback protocol.

The kernel selects the fixed 2.8 V supply. Positive requests use the
[F21 timing policy](Motor.cpp)
with F21 limits of 15 to 15000 ms. Zero cancels playback. The HAL advertises
no amplitude control or predefined effects.

Run `tests/run.sh` on Linux for simulated discovery, timing, cancellation
and error handling. Check the service on the phone with
`VtsHalVibratorTargetTest`, regulator readback and acoustic pulse measurements.

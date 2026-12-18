# Qin F21 Pro

LineageOS 24 (Android 17) boots to the launcher with
[ACK 6.18.39](https://github.com/alltechdev/android_kernel_duoqin_mt6761-ack).

## Hardware status

[Alpha 12](https://github.com/alltechdev/android_device_duoqin_f21pro/releases/tag/f21pro-alpha12)
requires an unlocked 3/32 with the USA 6.1.3 layout, stock DTBO and slot A.
**Do not flash it on the 4/64.** The 4/64 test used its original boot verification metadata.

**Do not rely on Alpha 12 for calls.** A call can connect, but this build
lacks the modem voice audio path.

Keep the phone on for alarms. Android found no power-off alarm receiver
on either model.

Results below are from development builds.

### Works

- Boot to Home, touchscreen and keypad
- Double-tap to wake (off by default)
- LTE data and outgoing call setup on the 3/32
- Sending and receiving SMS and picture MMS on the 3/32
- 2.4 GHz Wi-Fi on both models. WPA2 Personal requires CCMP and a network that
  allows connections without protected management frames.
- Local-only WPA2 hotspot on the 3/32
- Bluetooth LE data transfer
- [Front and rear photos](camera/ORIGIN.md) in Aperture

### Doesn't work reliably

- On the 3/32, the modem failed to start on a development build, leaving the phone without service
- On the 4/64, a failed hotspot start left Wi-Fi off
- In one test, USB failed to reconnect after unplugging the 3/32. The cause is unknown.
- In isolated tests, Clock calculated snooze deadlines up to 59.9 seconds early.
  Actual alarm timing remains unverified.
- Camera preview runs at about 3 fps on both models
- Video is slow and colors can look too warm
- GPS reports satellite status. No position fix indoors.

### Not yet tested end to end

- Two-way call audio
- Standby and wake on battery power on both models
- Internet tethering
- Video recording with sound and Bluetooth headset calls
- Outdoor GPS navigation
- Cellular service on the 4/64

## Build inputs

- Place this tree at `device/duoqin/f21pro` in a
  [LineageOS 24 workspace](https://github.com/LineageOS/android/tree/lineage-24.0).
- Place the F21 kernel at `kernel/platform/kernel-6.18/common`.
  [BoardConfig.mk](BoardConfig.mk) selects the Kleaf target `kernel_f21_aarch64`.
- Install [LLVM with SPARC support](touch/README.md) for the GSL3680 firmware.
- Extract the [vendor files](proprietary-files.txt) and [audio files](audio/proprietary-files.txt)
  from a local F21 USA 6.1.3 dump. Keep the extracted files local.
- Build the [IMS app](radio/ims/) from the same firmware before running Soong.
- Build [Traditional T9 Lite](tt9/) with `python3 device/duoqin/f21pro/tt9/build.py` before running Soong.

Install the [platform sources](platform/) from the workspace root on clean
checkouts of the [listed revisions](platform/ORIGINS.md).

```sh
src=device/duoqin/f21pro/platform
for project in frameworks/base packages/apps/Aperture packages/apps/Contacts packages/apps/DeskClock packages/apps/Dialer packages/apps/SetupWizard packages/apps/Launcher3 packages/apps/Messaging packages/apps/CarrierConfig external/drm_hwcomposer; do
    cp -R "$src/$project/." "$project/"
done
cp "$src/external/wpa_supplicant_8/hostapd/Android.bp.in" external/wpa_supplicant_8/hostapd/Android.bp
cp "$src/external/wpa_supplicant_8/src/ap/hw_features.c" external/wpa_supplicant_8/src/ap/
(cd device/duoqin/f21pro && ./extract-files.py /path/to/dump)
source build/envsetup.sh
lunch lineage_f21pro-cp2a-userdebug
```

## Keypad

Hold 8 for volume up or 0 for volume down. If the first hold opens the
volume panel, hold again while it’s visible.

On Home, press a digit, star or hash to open Dialer with that key entered.
End returns Home from apps and Overview, then sleeps on Home.
The 4 × 4 launcher adapts [Michal Brzozowski’s DumberOS work](platform/ORIGINS.md).
Grid migration and shortcut retention still need testing.

## Board details

The [key layout](keylayout/mtk-kpd.kl) covers 92 stock scan codes. The [IR service](ir)
uses the [AOSP AIDL interface](https://github.com/LineageOS/android_hardware_interfaces/tree/a0221f11248a924532444fc7de85d41998b9fe1e/ir/aidl/default/)
and converts pulse timings into [SPI transfers](ir/Waveform.h).
See [graphics](graphics/) for DMA-BUF allocation and PowerVR compatibility.

The kernel loads at `0x40000000`. Stock Android 11 used `0x40080000`.
The shared [fstab](rootdir/fstab.mt6761) uses `md_udc` for metadata and
`para` for misc. The partition named `metadata` stays untouched.

Development images use AOSP test keys. The OTA package excludes firmware
and the existing DTBO. Boot control and updates still need device tests.

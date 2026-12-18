# Qin F21 Pro

LineageOS 24 (Android 17) boots to the launcher with
[ACK 6.18.39](https://github.com/alltechdev/android_kernel_duoqin_mt6761-ack).

LTE data, IMS registration and outgoing calls have worked on the test
phone. LTE registration remains intermittent. Two-way audio, incoming
calls and message delivery still need verification.

The phone joined open and WPA2 Personal networks on 2.4 GHz. WPA2
passed file transfers in both directions. A 2.4 GHz WPA2 local-only hotspot
also passed transfers in both directions. Bluetooth LE passed discovery,
reconnection and data exchange while Wi-Fi was active. Classic Bluetooth
audio and suspend remain under test.

Aperture saves rear (2592 × 1944) and front (1600 × 1200) photos.
Camera2 also supports 1280 × 720 preview and 2560 × 1920 rear JPEGs.
Silent 720p clips recorded at about 2 fps. Preview is slow. Video with
audio and flash remain unverified.
See the [camera provider notes](camera/ORIGIN.md) for app compatibility.

GNSS reports satellite status. A position fix remains unverified.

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
for project in frameworks/base packages/apps/Aperture packages/apps/Launcher3 packages/apps/Messaging packages/apps/CarrierConfig external/drm_hwcomposer; do
    cp -R "$src/$project/." "$project/"
done
cp "$src/external/wpa_supplicant_8/hostapd/Android.bp.in" external/wpa_supplicant_8/hostapd/Android.bp
cp "$src/external/wpa_supplicant_8/src/ap/hw_features.c" external/wpa_supplicant_8/src/ap/
(cd device/duoqin/f21pro && ./extract-files.py /path/to/dump)
source build/envsetup.sh
lunch lineage_f21pro-cp2a-userdebug
```

## Keypad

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

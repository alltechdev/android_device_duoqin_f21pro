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
Preview is slow. Video and flash are unsupported.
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

Install the [End key sources](platform/) in a clean checkout.
Use [frameworks/base](https://github.com/LineageOS/android_frameworks_base/tree/abe81da4adf8515555ddc06716df3518fe88a22d) and
[Launcher3](https://github.com/LineageOS/android_packages_apps_Launcher3/tree/cdbaf5ab58de2cd776730e69ce782831026eaf3d).
The F21 changes add power behavior 10 to Android and Quickstep. End returns
Home from apps and Overview, then sleeps on Home. Keep the policy and
overlay together.

Apply the patches below once from the workspace root. The [hostapd patch](wifi/hostapd-legacy-11g.patch)
allows 802.11g when the radio lacks HT support. The [carrier patch](radio/f21-carrier.patch) restores
the F21 USA 6.1.3 VoLTE provisioning default for the Verizon fallback
profile on this device.

```sh
cp -R device/duoqin/f21pro/platform/frameworks/base/. frameworks/base/
cp -R device/duoqin/f21pro/platform/packages/apps/Launcher3/. packages/apps/Launcher3/
git -C external/drm_hwcomposer apply "$PWD/device/duoqin/f21pro/graphics/drm_hwcomposer.patch"
git -C external/wpa_supplicant_8 apply "$PWD/device/duoqin/f21pro/wifi/hostapd-legacy-11g.patch"
git -C packages/apps/Launcher3 apply "$PWD/device/duoqin/f21pro/launcher/home-dial.patch"
git -C packages/apps/CarrierConfig apply "$PWD/device/duoqin/f21pro/radio/f21-carrier.patch"
(cd device/duoqin/f21pro && ./extract-files.py /path/to/dump)
source build/envsetup.sh
lunch lineage_f21pro-cp2a-userdebug
```

## Keypad

On Home, press a digit, star or hash to open Dialer with that key entered.
The [Launcher3 patch](launcher/home-dial.patch) targets
[LineageOS Launcher3](https://github.com/LineageOS/android_packages_apps_Launcher3/tree/cdbaf5ab58de2cd776730e69ce782831026eaf3d)
and adapts [Michal Brzozowski’s DumberOS work](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/98bf692cc77104eb87b4ad1802288817a67de217).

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

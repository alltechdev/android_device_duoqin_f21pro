# Qin F21 Pro

LineageOS 24 · Android 17 · [Kernel 6.18.39](https://github.com/alltechdev/android_kernel_duoqin_mt6761-ack)

Both the **3/32** and **4/64** boot the same kernel and system images.

[Downloads and installation](https://github.com/alltechdev/android_device_duoqin_f21pro/releases) · USA 6.1.3 layout, stock DTBO, slot A.

## Works

- Display, touchscreen, keypad and optional double-tap to wake
- 2.4 GHz Wi-Fi and Bluetooth LE data transfer
- [Front and rear photos](camera/ORIGIN.md)
- LTE data on both models
- Local hotspot on both models, with automatic return to the saved Wi-Fi network
- Outdoor GPS on the 4/64
- SMS and picture MMS on the 3/32
- Two-way calls through the earpiece and speaker on the 4/64 (test build only)

## Limitations

- Calls on a released package still need a test. Incoming audio on the 3/32 is still under test.
- Camera preview and video are slow. Colors can look warm.
- WPA2 needs CCMP with protected management frames optional or off.

## Not yet verified

- GPS on the 3/32, battery standby and internet tethering
- Bluetooth headset calls and video recording with sound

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
checkouts of the [listed revisions](platform/ORIGINS.md). The installer checks
all projects before writing. Use `--check` to verify an existing installation.

```sh
python3 device/duoqin/f21pro/install-platform.py
(cd device/duoqin/f21pro && ./extract-files.py /path/to/dump)
source build/envsetup.sh
lunch lineage_f21pro-cp2a-userdebug
```

## Verify signed images

Run this from the Android source tree with the seven unpacked images
and a trusted directory containing `boot.avbpubkey`, `vbmeta_system.avbpubkey`
and `vbmeta_vendor.avbpubkey`.

```sh
python3 device/duoqin/f21pro/verify-avb.py "$PRODUCT_OUT" /path/to/public-keys
```

Compare the digest with `adb shell getprop ro.boot.vbmeta.digest` after boot.
The F21 Pro uses AOSP’s public test root, so keep the child keys independent
of the images being checked.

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

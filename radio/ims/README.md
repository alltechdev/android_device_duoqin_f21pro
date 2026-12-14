# F21 IMS service

Build the unsigned input locally from an unsparsed F21 USA 6.1.3
`system_a.img`. Run from the Lineage workspace root on Linux with
Python 3 and `debugfs`. The script uses the checkout's JDK, apktool, D8
and zipalign. It requires a fresh output path.

```sh
ims=device/duoqin/f21pro/radio/ims
python3 -B "$ims/build.py" . /path/to/system_a.img "$ims/F21ImsService.apk"
```

The script verifies the MediaTek IMS APK and three framework JARs,
adapts their Android 11 calls for Android 17 and bundles the referenced
classes. The local metrics adapter counts requests without retaining
subscriber data. Soong signs the privileged app with the platform key.

DataAssist sends the single SIM's mobile data and roaming preferences
to the MediaTek assist service, following the F21 USA 6.1.3
MtkTelephonyAssist protocol. The APK provides the HIDL implementation.
The Java declarations in `compile-only` stay on the build host.

The generated APK contains proprietary code. Keep it local.

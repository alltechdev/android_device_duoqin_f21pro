# Qin F21 Pro Boot Control

This F21 implementation uses the Android Open Source Project's frozen
[Boot Control AIDL v1](https://android.googlesource.com/platform/hardware/interfaces/+/refs/heads/main/boot/aidl/)
and the Linux MMC userspace interface. The device code is under Apache 2.0.
See the [Android notices](../platform/NOTICE) and the
[Apache 2.0 license](https://www.apache.org/licenses/LICENSE-2.0).

The Qin USA 6.1.3 boot chain uses the standard records on `para` and a
separate eMMC boot region selector. The reader checks both. Only the
bootloader supplies the running slot suffix. The normal service starts in
`early_hal`. Recovery uses its own service in `hal`.

The service registers without changing storage. Binder clients can request
persistent changes. A bootable flag alone cannot establish that a bank
contains working firmware. Verify each board's boot regions, recovery,
metadata and signed images before any slot change.

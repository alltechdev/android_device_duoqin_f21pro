# F21 Pro touchscreen

The [GSL3680 firmware sources](https://github.com/alltechdev/android_kernel_duoqin_mt6761/tree/6237a400236c4e73642cfa956167f7db8baf4b62/firmware/f21-gsl3680)
build with Python 3 and host LLVM with SPARC support. Install the Debian or
Ubuntu `llvm` package for `llvm-mc`, `llvm-nm`, `llvm-readobj` and `llvm-objcopy`.

The Android build checks both SHA-256 digests against the F21 driver pins
and installs the controller program and panel profile in `/lib/firmware` in
the shared recovery and normal boot ramdisk. To build just the two files,
run `python3 -B build.py /tmp/f21-touch` from this directory.

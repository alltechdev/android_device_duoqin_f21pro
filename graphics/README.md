# PowerVR memory allocation

The F21's two gralloc binaries import the [legacy ION interface](https://android.googlesource.com/platform/system/memory/libion/+/abd899da1a42064c66067bc84f427bf27edd81f9/include_legacy/ion/ion.h).
The [adapter](Ion.cpp) implements the [ION entry points](ion.map.txt)
used by the stock gralloc libraries.

System, multimedia and framebuffer
requests select the cached or uncached DMA heap. Camera, protected and
mixed heap requests fail explicitly. Physical address queries, MediaTek
custom ioctls, device import and cache coherence need separate verification.

Only gralloc redirects its direct ION free probe and heap query to the
adapter. It reports one system heap backed by DMA-BUF.

Run the host descriptor and error tests from this directory.

```sh
g++ -std=c++17 -Wall -Wextra -Werror IonTest.cpp -Wl,--wrap=open,--wrap=ioctl -o /tmp/f21-ion-test
/tmp/f21-ion-test
```

The test uses memory files in place of DMA heaps. It cannot validate
allocation on the phone or prove GPU access.

## PowerVR link dependencies

The stock libsrv_um and libPVRMtkutils libraries import each other. During
extraction, LLVM IFS reads libPVRMtkutils exports for each ABI. Soong uses
these interfaces only for linking and ELF checks. Both original libraries
ship in vendor with their runtime dependencies intact.

Eight ARM32 drivers import arithmetic routines under private or deprecated
Bionic versions. The vendor library libf21_aeabi exports only those nine
functions from Android's LLVM compiler-rt builtins. Extraction adds this
dependency and clears the old version tags on the affected imports.

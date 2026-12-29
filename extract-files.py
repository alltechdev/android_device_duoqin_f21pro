#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

from hashlib import sha256
from pathlib import Path
import subprocess

from audio.fixups import audio_fixups
from extract_utils.file import FileTree
from extract_utils.tools import patchelf_version_path_map
from extract_utils.fixups_blob import blob_fixup
from extract_utils.fixups_lib import lib_fixups
from extract_utils.main import ExtractUtils, ExtractUtilsModule

# Restrict the allocator compatibility library to actual libion consumers.
ion_clients = (
    'vendor/lib/hw/gralloc.rogue.so',
    'vendor/lib/libdpframework.so',
    'vendor/lib/libgralloc_extra.so',
    'vendor/lib/libgralloc_metadata.so',
    'vendor/lib/libion_mtk.so',
    'vendor/lib64/hw/gralloc.rogue.so',
    'vendor/lib64/libdpframework.so',
    'vendor/lib64/libgralloc_extra.so',
    'vendor/lib64/libgralloc_metadata.so',
    'vendor/lib64/libion_mtk.so',
)
# Keep both real DSOs in PRODUCT_PACKAGES. Only Soong link dependencies
# use the export table, breaking the libsrv_um <-> libPVRMtkutils cycle.
deps = {**lib_fixups, 'libPVRMtkutils': lambda name, partition: name + '.link'}


def vulkan_fixup():
    return (blob_fixup().fix_soname()
            # Android 17's vendor libnativewindow interface omits symbol versions.
            .clear_symbol_version('AHardwareBuffer_acquire')
            .clear_symbol_version('AHardwareBuffer_allocate')
            .clear_symbol_version('AHardwareBuffer_createFromHandle')
            .clear_symbol_version('AHardwareBuffer_describe')
            .clear_symbol_version('AHardwareBuffer_getNativeHandle')
            .clear_symbol_version('AHardwareBuffer_release'))


fixups = {
    # Android already installs the unrelated netlink libmnl.so.
    "vendor/bin/mnld": blob_fixup().replace_needed("libmnl.so", "libf21_mnl.so"),
    # Binder needs Android 17 String16 before libmtkutils exports its legacy ABI.
    'vendor/bin/hw/mtkfusionrild': blob_fixup().add_needed('libutils.so'),
    ('vendor/lib/libsysenv.so', 'vendor/lib64/libsysenv.so', 'vendor/lib64/libnvram.so'):
        blob_fixup().add_needed('libf21_radio_compat.so'),
    'vendor/lib/hw/vulkan.mt6761.so': vulkan_fixup(),
    'vendor/lib64/hw/vulkan.mt6761.so': vulkan_fixup(),
}
for name in ion_clients:
    fixups[name] = blob_fixup().replace_needed('libion.so', 'libf21_ion.so')

# ARM32 PowerVR imports arithmetic helpers from private Bionic versions.
# Use the compiler-rt implementations shipped with the platform toolchain.
for name in (
    'vendor/lib/hw/gralloc.rogue.so',
    'vendor/lib/egl/libGLESv1_CM_mtk.so',
    'vendor/lib/egl/libGLESv2_mtk.so',
    'vendor/lib/libIMGegl.so',
    'vendor/lib/libglslcompiler.so',
    'vendor/lib/libsrv_um.so',
    'vendor/lib/libusc.so',
    'vendor/lib/hw/vulkan.mt6761.so',
):
    fix = fixups.setdefault(name, blob_fixup())
    fix.add_needed('libf21_aeabi.so')
    for symbol in (
        '__aeabi_d2ulz',
        '__aeabi_f2lz',
        '__aeabi_idiv',
        '__aeabi_idivmod',
        '__aeabi_l2f',
        '__aeabi_ldivmod',
        '__aeabi_uidiv',
        '__aeabi_uidivmod',
        '__aeabi_uldivmod',
    ):
        fix.clear_symbol_version(symbol)

def route_gralloc_ioctl(ctx, file, file_path, *, tmp_dir):
    table = Path(tmp_dir) / 'gralloc-symbols.txt'
    table.write_text('ioctl f21_ion_ioctl\n')
    subprocess.run([patchelf_version_path_map['0_18'], '--rename-dynamic-symbols',
                    str(table), file_path], check=True)


for arch in ('lib', 'lib64'):
    fixups[f'vendor/{arch}/hw/gralloc.rogue.so'].clear_symbol_version('ioctl').call(route_gralloc_ioctl)

fixups.update(audio_fixups)
module = ExtractUtilsModule('f21pro', 'duoqin', lib_fixups=deps, blob_fixups=fixups,
                            skip_main_proprietary_file=True)
main = module.add_proprietary_file('proprietary-files.txt')
audio = module.add_proprietary_file('audio/proprietary-files.txt')


def combine_packages(ctx, packages_ctx):
    # Audio and Bluetooth use the same NVRAM libraries on different ABIs.
    # Emit one multilib module per library while keeping both pin lists intact.
    for file in audio.file_list.package_files:
        main.file_list.package_files.add(file)
    audio.file_list.package_files = FileTree()


main.add_pre_makefile_generation_fn(combine_packages)


def verify_wfc():
    root = Path(module.vendor_path) / 'proprietary'
    manifest = Path(__file__).resolve().parent / 'radio/wfc.sha256'
    rows = manifest.read_text().splitlines()
    listed = (manifest.parent.parent / 'proprietary-files.txt').read_text().splitlines()
    start = listed.index('# Wi-Fi calling - F21 USA 6.1.3, SHA-256 pins in radio/wfc.sha256') + 1
    expected = listed[start:listed.index('', start)]
    if (len(set(expected)) != 32 or len(rows) != 32 or
            [row.split('  ')[-1] for row in rows] != expected):
        raise SystemExit('Incomplete F21 USA Wi-Fi calling manifest')
    for row in rows:
        digest, name = row.split('  ')
        blob = root / name
        if (blob.is_symlink() or not blob.is_file()
                or sha256(blob.read_bytes()).hexdigest() != digest):
            raise SystemExit(f'Expected F21 USA 6.1.3 file at {name}')


# The kernel loads these two files for PowerVR 1.13@5776728.
def verify_clark():
    root = Path(module.vendor_path) / 'proprietary/vendor/firmware'
    expected = {
        'rgx.fw': 'd8cc049c2c7cd313231172513b79add31601a45b7c7ecd70cd7de585aac453cf',
        'rgx.sh': '4b286427ddc51b0c0ab71c85194881032efe52655c015163fee6a25746ec6c45',
    }
    for name, digest in expected.items():
        file = root / name
        if not file.is_file() or sha256(file.read_bytes()).hexdigest() != digest:
            raise SystemExit(f'Expected F21 USA 6.1.3 firmware at {file}')


def generate_pvr_interface():
    vendor = Path(module.vendor_path)
    tool = Path(__file__).resolve().parents[3] / 'prebuilts/clang/host/linux-x86/clang-r584948/bin/llvm-ifs'
    target = vendor / 'pvr-interface'
    for arch in ('lib', 'lib64'):
        source = vendor / 'proprietary/vendor' / arch / 'libPVRMtkutils.so'
        output = target / arch / source.name
        output.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([tool, '--input-format=ELF', '--strip-needed', '--strip-undefined',
                        f'--output-elf={output}', source], check=True)
    (target / 'Android.bp').write_text("""// Generated from the F21 PowerVR exports.
cc_prebuilt_library_shared {
    name: "libPVRMtkutils.link",
    stem: "libPVRMtkutils",
    vendor: true,
    installable: false,
    compile_multilib: "both",
    strip: { none: true },
    arch: {
        arm: { srcs: ["lib/libPVRMtkutils.so"] },
        arm64: { srcs: ["lib64/libPVRMtkutils.so"] },
    },
}
""")


def generate_loader_interface(directory, loader, interface, bits, client, extra=()):
    # Plugins resolve callbacks from their loader. Give the ELF checker its
    # exports without installing a duplicate or changing DT_NEEDED order.
    vendor = Path(module.vendor_path)
    tool = Path(__file__).resolve().parents[3] / 'prebuilts/clang/host/linux-x86/clang-r584948/bin/llvm-ifs'
    source = vendor / 'proprietary/vendor' / loader
    target = vendor / directory
    target.mkdir(exist_ok=True)
    subprocess.run([tool, '--input-format=ELF', '--strip-needed', '--strip-undefined',
                    f'--soname={interface}.so', f'--output-elf={target / interface}.so',
                    source], check=True)
    (target / 'Android.bp').write_text(f"""// Generated from F21 {loader} exports.
cc_prebuilt_library_shared {{
    name: "{interface}.link",
    stem: "{interface}",
    vendor: true,
    installable: false,
    compile_multilib: "{bits}",
    strip: {{ none: true }},
    srcs: ["{interface}.so"],
}}
""")
    bp = vendor / 'Android.bp'
    text = bp.read_text()
    start = text.index(f'name: "{client}",')
    end = text.index('\n}', start)
    pos = text.index('shared_libs: [', start, end) + len('shared_libs: [')
    libs = (interface + '.link', *extra)
    entries = ''.join(f'\n                "{name}",' for name in libs)
    bp.write_text(text[:pos] + entries + text[pos:])


if __name__ == '__main__':
    module.add_postprocess_fn(lambda ctx: verify_clark())
    ExtractUtils.device(module).run()
    # Makefile regeneration and incomplete copies skip postprocessing.
    verify_clark()
    verify_wfc()
    generate_pvr_interface()
    generate_loader_interface('ut-interface', 'lib64/libutinterface_md.so',
                              'libutinterface_md', 64, 'libutinterface_custom_md')
    # mnld exports mtk_gps_sys_agps_disaptcher_callback and loads libcutils
    # for property_get. Neither is a direct DT_NEEDED entry of the GPS DSO.
    generate_loader_interface('mnld-interface', 'bin/mnld', 'libf21_mnld',
                              32, 'libf21_mnl', ('libcutils',))

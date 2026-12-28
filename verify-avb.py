#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Check the F21 Pro AVB chain from the Android source tree before flashing."""

import argparse
import hashlib
import io
import os
from pathlib import Path
import stat
import struct
import sys

TOP = Path(os.environ.get("ANDROID_BUILD_TOP", Path(__file__).resolve().parents[3]))
sys.path.insert(0, str(TOP / "external/avb"))
import avbtool as avb

# BoardConfig.mk uses AOSP's public test root. Pin the child keys separately.
ROOT_SHA256 = "22de3994532196f61c039e90260d78a93a4c57362c7e789be928036e80b77c8c"
SLOTS = {"boot": 3, "vbmeta_system": 2, "vbmeta_vendor": 4}
TREES = {"vbmeta_system": ["product", "system"], "vbmeta_vendor": ["vendor"]}


def stamp(path):
    st = path.lstat()
    if not stat.S_ISREG(st.st_mode):
        raise ValueError(f"Expected a regular file at {path}")
    return st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns


def descriptors(tool, path):
    image = avb.ImageHandler(str(path), read_only=True)
    footer, header, entries, _ = tool._parse_image(image)
    if bool(footer) != (path.name == "boot.img"):
        raise ValueError(f"Unexpected footer layout in {path.name}")
    if header.flags or not header.algorithm_type:
        raise ValueError(f"Expected signed, enforcing metadata in {path.name}")
    return [entry for entry in entries if not isinstance(entry, avb.AvbPropertyDescriptor)]


def check_layout(tool, images, keys):
    root = images / "vbmeta.img"
    if root.stat().st_size != 4096:
        raise ValueError("Expected a 4 KiB vbmeta.img")
    data = root.read_bytes()
    header = avb.AvbVBMetaHeader(data[:avb.AvbVBMetaHeader.SIZE])
    offset = header.SIZE + header.authentication_data_block_size + header.public_key_offset
    key = data[offset:offset + header.public_key_size]
    if hashlib.sha256(key).hexdigest() != ROOT_SHA256:
        raise ValueError("Unexpected F21 Pro root key")

    chain = descriptors(tool, root)
    if len(chain) != len(SLOTS) or not all(isinstance(d, avb.AvbChainPartitionDescriptor)
                                           for d in chain):
        raise ValueError("Expected exactly three chained partitions")
    if {d.partition_name: d.rollback_index_location for d in chain} != SLOTS:
        raise ValueError("Unexpected partition or rollback index location")
    for entry in chain:
        name = entry.partition_name
        if entry.flags or entry.public_key != keys[name]:
            raise ValueError(f"Unexpected flags or public key for {name}")
        children = descriptors(tool, images / (name + ".img"))
        kind = avb.AvbHashDescriptor if name == "boot" else avb.AvbHashtreeDescriptor
        if not all(isinstance(d, kind) and d.hash_algorithm == "sha256" and not d.flags
                   for d in children):
            raise ValueError(f"Unexpected verification policy in {name}")
        if sorted(d.partition_name for d in children) != TREES.get(name, ["boot"]):
            raise ValueError(f"Unexpected protected partitions in {name}")
    return key


def verify(images, key_dir):
    files = [images / (name + ".img")
             for name in ("vbmeta", *SLOTS, "system", "product", "vendor")]
    key_files = {name: key_dir / (name + ".avbpubkey") for name in SLOTS}
    before = {p: stamp(p) for p in files + list(key_files.values())}
    keys = {k: p.read_bytes() for k, p in key_files.items()}
    tool = avb.Avb()
    key = check_layout(tool, images, keys)

    # A PEM passed as key_path also applies to every child. The boot and
    # filesystem metadata each have their own signer.
    root = str(images / "vbmeta.img")
    expected = [f"{name}:{SLOTS[name]}:{path}" for name, path in key_files.items()]
    tool.verify_image(root, key_path=None, expected_chain_partitions=expected,
                      follow_chain_partitions=True, accept_zeroed_hashtree=False,
                      expected_key=key)
    output = io.BytesIO()
    tool.calculate_vbmeta_digest(root, "sha256", output, "hex")
    if any(stamp(p) != identity for p, identity in before.items()):
        raise ValueError("Input changed during verification")
    return output.getvalue().decode("ascii").strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("images", type=Path, help="directory of seven unpacked images")
    parser.add_argument("keys", type=Path,
                        help="directory with trusted boot, vbmeta_system and vbmeta_vendor .avbpubkey files")
    args = parser.parse_args()
    try:
        digest = verify(args.images, args.keys)
    except (OSError, ValueError, LookupError, struct.error, avb.AvbError) as error:
        parser.exit(1, f"AVB verification failed: {error}\n")
    print(f"ro.boot.vbmeta.digest={digest}")


if __name__ == "__main__":
    main()

# SPDX-License-Identifier: GPL-2.0-only
"""Generate the F21 GSL3680 register protocol from its page address map."""
import hashlib
import struct

# Boot configuration, vector and executable ranges in controller write order.
PAGES = (*range(2,10), 30, 31, 0, 1, *range(26,30), *range(32,164))
PAGE_BYTES = 128
VALUE_BYTES = len(PAGES)*PAGE_BYTES
STREAM_SHA = '2378ff547c83be65ed4ecf88a57cf6c98fc35c9002759960347aa36c5a53f7c7'


def expand(values):
    if len(values)!=VALUE_BYTES:
        raise ValueError('expected 148 pages of 32 words')
    stream = bytearray()
    for i, page in enumerate(PAGES):
        stream.extend(struct.pack('<II', 0xf0, page))
        for reg in range(0, PAGE_BYTES, 4):
            offset = i*PAGE_BYTES+reg
            stream.extend(struct.pack('<I', reg))
            stream.extend(values[offset:offset+4])
    if hashlib.sha256(stream).hexdigest()!=STREAM_SHA:
        raise ValueError('controller stream mismatch')
    return bytes(stream)

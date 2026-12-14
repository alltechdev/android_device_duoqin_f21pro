#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
# Public gslx680.h tuning defaults adapted from drivers/input/touchscreen/gslX680.h
# Copyright (c) 2012 Shanghai Basewin
# Guan Yuwei<guanyuwei@basewin.com>
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
"""Lossless host tuning recipe for the pinned F21 panel. No device I/O.

Basewin defaults and the board shake threshold come from GPL headers in
rockchip-linux/kernel 9ead5f3cbd6e0abd0ac70002205993c953c227ea.
The panel dimensions and scan timing come from the assembled controller.
"""
from hashlib import sha256
import struct

CONFIG_SHA256 = 'fe95968a7913186d5fef5e4062a8f22f8acf1024075e41ba3bc85f3de7c1e9ca'
TABLE = struct.Struct('<512I')


def public_defaults():
    """Build a fresh list of public fields, with placeholders for board data."""
    words = [0]*512
    words[1] = len(words)
    words[17] = 5
    # f21-gsl.c requires lcm-resolution = <480 640>.
    words[20] = (480 << 16) | 640
    words[22:24] = [0x5100, 0x8e00]
    words[25] = 0x320014
    words[32] = 4
    words[34] = 128**2
    words[40] = 0x1b6db688
    words[41] = 256  # tp_gslx680_board.h shake_min
    words[58:61] = [0x804000, 0x90040, 0x90001]
    words[67:72] = [0x14012c, 0xa003c, 0xa0078, 0x400, 0x1081]
    words[97:100] = [0x3200384, 0x64, 0x503e8]
    words[256] = 0x220
    # Each source constant packs four ascending lanes, most significant first.
    # The final host image still serializes every word little endian.
    for start in (265, 281, 297, 345):
        words[start:start+16] = struct.unpack('>16I', bytes(range(64)))
    words[384:389] = [3, 0x101, 0, 0x100, 0]
    words[389:393] = [32 >> n for n in range(4)]
    words[457] = 4
    return words


def _verify(raw):
    if len(raw) != TABLE.size or sha256(raw).hexdigest() != CONFIG_SHA256:
        raise ValueError('F21 GSL tuning identity mismatch')


RECORDS_SHA256 = '2378ff547c83be65ed4ecf88a57cf6c98fc35c9002759960347aa36c5a53f7c7'


def matrix_fields(records: bytes):
    """Cross-check drive/sense counts on two independent controller pages."""
    page = None
    fields = {}
    for reg, value in struct.iter_unpack('<II', records):
        if reg == 0xf0:
            page = value
        elif page in (5, 6, 7):
            fields[page,reg] = value
    drive = fields[5,0x78]
    sense = fields[5,0x7c]
    if drive != fields[6,0] or sense != fields[6,8] or max(drive,sense) > 65535:
        raise ValueError('Inconsistent matrix dimensions')
    return {16:fields[7,0x48], 18:(sense << 16) | drive,
            35:fields[5,0x1c], 36:fields[5,0x20]}


def configure(records, format_id, shake_threshold, dimensions):
    if sha256(records).hexdigest() != RECORDS_SHA256:
        raise ValueError('Unexpected controller records')
    words = public_defaults()
    for index, value in matrix_fields(records).items():
        words[index] = value
    words[0] = format_id
    words[33] = shake_threshold
    words[465] = dimensions
    words[19] = words[18]  # Equal normal and no-key matrix dimensions on F21.
    words[15] = sum(words[16:]) & 0xffffffff
    raw = TABLE.pack(*words)
    _verify(raw)
    return raw

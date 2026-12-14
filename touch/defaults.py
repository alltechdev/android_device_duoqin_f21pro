# SPDX-License-Identifier: GPL-2.0-only
# Adapted from drivers/input/touchscreen/{gslx6801,gsl3673,gslx680,tp_gslx680_board}.h
# in rockchip-linux/kernel 9ead5f3cbd6e0abd0ac70002205993c953c227ea.
# Copyright (c) 2012 Shanghai Basewin
# Guan Yuwei<guanyuwei@basewin.com>
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
"""Public scan defaults used by the F21 controller. No executable data."""
import struct

import layout


def pair(high, low):
    return (high & 0xffff) << 16 | (low & 0xffff)


def lanes(*values):
    return int.from_bytes(struct.pack('4B', *values), 'big')


def settings():
    # The largest matching set is in gslx6801.h. Keep fields grouped by
    # consumer. Tests compare each register against that header.
    common = {
        0x15c:32, 0x168:lanes(0,6,100,20), 0x16c:lanes(16,1,2,10),
        0x1dc:20, 0x1e4:0x1a0ac00a, 0x1e8:2, 0x1ec:15, 0x1f8:(-20)&0xffffffff,
        0x204:0x1660b, 0x210:pair(-500,-250), 0x230:1<<16,
        0x23c:pair(0,600), 0x244:lanes(4,2,10,0),
        # Lane and sample bounds in range_watch.
        0x274:pair(20,10), 0x27c:(50<<26)|(7500<<13)|500,
        0x288:180, 0x28c:0x66666666, 0x290:10, 0x2d0:0xffffffff,
        # Baseline fall shifts, interval, update periods and output pulse.
        0x30c:lanes(4,3,4,2), 0x310:50, 0x314:lanes(20,20,1,10),
        0x31c:1, 0x320:10500, 0x330:0xf8010005, 0x338:3,
        0x340:1<<31, 0x344:pair(24,24), 0x34c:lanes(4,4,4,2),
        0x354:3600, 0x358:pair(10,300), 0x35c:lanes(0,128,100,8),
        0x360:lanes(16,16,8,0),
        # Threshold factors, minimum ages, peak counts and extra samples.
        0x3b4:300, 0x3b8:260, 0x3bc:220, 0x3cc:lanes(50,15,15,3),
        0x464:lanes(0,0,2,1), 0x468:lanes(0,0,8,4),
        0x46c:pair(102,205), 0x470:205, 0x474:140,
    }
    peripheral = 0xff080000
    for i, offset in enumerate((0x10,0x120,0x140,0x160)):
        common[0x3a4+4*i] = peripheral + offset
    # apply_pairs writes these offsets in order and stops at the sentinel.
    writes = ((0x94,pair(7,17)), (0x90,4<<16), (0x68,3<<16),
              (0x64,0x01002582), (0x60,0), (0x4c,pair(25,32767)))
    for i, (offset,value) in enumerate(writes):
        common[0x480+8*i] = peripheral + offset
        common[0x484+8*i] = value
    return {
        'gslx6801.h':common,
        'gsl3673.h':{0x24c:lanes(154,6,0,5), 0x460:300},
        'tp_gslx680_board.h':{
            0x350:pair(2,1), 0x388:lanes(5,11,4,10), 0x38c:lanes(7,17,6,16),
            0x390:lanes(9,19,8,18), 0x394:0x123456,
        },
        'gslx680.h':{0x424:pair(502,503), 0x428:pair(504,505)},
    }


def install(data):
    for group in settings().values():
        for address, value in group.items():
            layout.place(data, address, value)
    # F21 window and delay reuse the peak thresholds. Packed sample rows
    # occupy an even number of halfwords.
    layout.place(data,0x1d4,data[layout.index(0x474)])
    layout.place(data,0x374,data[layout.index(0x460)])
    sense=data[layout.index(0x308)]
    layout.place(data,0x47c,(sense+1)&~1)

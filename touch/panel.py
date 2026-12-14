# SPDX-License-Identifier: GPL-2.0-only
"""Construct repeated board fields for the F21 12 by 9 GSL matrix."""
import struct

import layout
import tuning

DRIVE = 12
SENSE = 9
ADC_MAX = (1 << 12) - 1


def fields():
    result = {}

    def put(address, value):
        if address % 4 or address in result or not 0 <= value < 2**32:
            raise ValueError('invalid panel field')
        result[address] = value

    def packed(address, values):
        for i, (word,) in enumerate(struct.iter_unpack('>I', bytes(values))):
            put(address + 4*i, word)

    # Empty portions of the F21 parameter blocks. Include only verified
    # spans, never default an unclassified setting to zero.
    for first, end in ((0x100,0x15c), (0x174,0x17c), (0x184,0x1a4),
                       (0x1ac,0x1d0), (0x214,0x230), (0x2d4,0x2f4),
                       (0x364,0x374), (0x430,0x440), (0x51c4,0x51e8)):
        for address in range(first, end, 4):
            put(address, 0)
    for address in (0x160,0x1d8,0x1e0,0x1f0,0x1f4,0x1fc,0x200,0x20c,
                    0x240,0x250,0x280,0x2a4,0x2a8,0x304,0x318,0x37c,
                    0x398,0x3c0,0x3d0,0x478,0x518c,0x51f4):
        put(address, 0)

    # Reuse the host defaults that are independent of the controller.
    host = tuning.public_defaults()
    for address, index in ((0x1a4,22), (0x1a8,23), (0x1d0,41), (0x208,98),
                           (0x248,67), (0x284,17), (0x2ac,70), (0x2f4,256),
                           (0x334,32), (0x378,68), (0x39c,69), (0x3a0,71),
                           (0x45c,391)):
        put(address, host[index])
    for address in (0x170,0x234,0x298,0x33c,0x348):
        put(address, ADC_MAX)
    packed(0x254, range(32))
    # Unity in the controller's seven-fractional-bit gain convention.
    packed(0x278, [128]*4)
    packed(0x2b0, [128]*31+[0])

    # The outer drive rows form individual banks. The two equal interior
    # banks use all their samples in rank_mean. Intervals are inclusive.
    middle = (DRIVE-2)//2
    banks = ((0,0), (1,middle), (middle+1,DRIVE-2), (DRIVE-1,DRIVE-1))
    put(0x3d4, len(banks))
    for i, (first,last) in enumerate(banks):
        put(0x3d8+4*i, last<<16 | first)
        put(0x3e8+4*i, (last-first)<<16)
    # center_rows and lane_variation consume two zero-terminated lists.
    for i in (0,1):
        cols = list(range(1+i,SENSE+1,2))
        packed(0x440+12*i, cols+[0]*(12-len(cols)))
    put(0x458, (SENSE//2)<<16 | (SENSE//2-1))
    # apply_pairs terminates on -16. Six of sixteen slots are populated.
    for i in range(6,16):
        put(0x480+8*i, (-16)&0xffffffff)
        put(0x484+8*i, 0)
    return result


def install(data):
    for address, value in fields().items():
        layout.place(data, address, value)
    # Reserve the scan setting mirror and trailer ID for final relocation.
    for address in (0x32c,0x5180):
        layout.place(data, address, 0)


def finalize(values):
    """Resolve the two fields that depend on owner settings."""
    at = layout.index
    if values[at(0x32c)] or values[at(0x5180)]:
        raise ValueError('panel relocation already populated')
    values[at(0x32c)] = values[at(0x164)]
    layout.relocate_checksum(values)
    # The trailer ID is the low half of the second reset marker. SPARC
    # sethi provides bits 31..10 and the relocated or supplies bits 9..0.
    marker = (values[at(0xf8)] << 10) | (values[at(0xfc)] & 0x3ff)
    values[at(0x5180)] = marker & 0xffff


def lane_selectors():
    """Generate both selector progressions and the short repeated tail."""
    # A selector either advances its five-bit field with the low nibble
    # fixed at 15, or advances the nibble with the upper field fixed at 31.
    stride=(SENSE+1)&~1
    split=DRIVE//2
    wide=[(i<<5)|15 for i in range(17,17+stride)]
    narrow=[(31<<4)|i for i in range(3,3+DRIVE-stride+split)]
    first=wide[:split]
    second=narrow[:DRIVE-stride]+wide[split:]
    third=narrow[DRIVE-stride:]
    # Preserve the upper mode nibble separately from the selector.
    # The first 18 halfwords go to write_lanes. Five more repeat the end
    # of the last group with a distinct final mode, then one padding slot.
    return ([first[0]]+[0x2000|v for v in first[1:]]+
            [0x4000|v for v in second[:-1]]+[0x7000|second[-1]]+
            third+third[1:-1]+[0x1000|third[-1],0])


def install_lanes(data):
    slots=lane_selectors()
    if len(slots)!=24:
        raise ValueError('unexpected lane table length')
    for i in range(0,len(slots),2):
        layout.place(data,0x400+2*i,(slots[i]<<16)|slots[i+1])

# SPDX-License-Identifier: GPL-2.0-only
"""Assemble the F21 touch program and its static board profile offline."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct

import layout
import panel
import defaults
import metadata
import routines
import tuning
from defaults import lanes, pair
from pages import expand

# Non-secret build identifiers from the supplied F21 image. The controller
# tag is the trailer's first field and also occurs in the reset marker.
# The host parser selects the 512-word layout for identifiers above 0xfff.
CONTROLLER_TAG = 0x1691
HOST_FORMAT_ID = 0xad5a1e


def match_axis(cells, span_trim, offset):
    """Q12 gain and signed origin used by gsl_point_id.c ScreenResolution."""
    span = cells * 64
    effective = span - span_trim
    gain = (4096 * span + effective//2) // effective
    return pair(gain, offset)


def board_profile(data):
    # Bit positions in gsl_FLAG_TYPE, also consumed by track_points.
    key_only_one, refe_rt, refe_var, graph_h, id_over = (1<<n for n in (8,10,11,21,30))
    options = key_only_one | refe_rt | refe_var | graph_h | id_over
    # The pairs select two interleaved groups of five. The final two
    # selectors are already supplied by the shared scan defaults.
    stride = data[layout.index(0x47c)]
    primary = [i^1 for i in range(stride//2)]
    secondary = [4,7,6,9,11]
    order = [value for group in zip(primary,secondary) for value in group]
    at = layout.index
    # The setup word at 0x164 shares the high half with the alternate
    # setting at 0x330. Its low half matches the write_lanes loop count.
    setup = pair(data[at(0x330)]>>16, 18)
    profile = {
        0x164:setup,
        0x238:pair(2,10),             # group_score last row and floor
        0x294:lanes(115,115,0,0),     # paired scan fields, units unknown
        0x29c:match_axis(panel.SENSE,4,2),
        0x2a0:match_axis(panel.DRIVE,8,2),
        0x380:lanes(*order[:4]),
        0x384:lanes(*order[4:8]),
        0x3c4:pair(80,80),
        0x3c8:options,
    }
    if data[at(0x388)]>>16 != int.from_bytes(bytes(order[8:]),'big'):
        raise ValueError('inconsistent final scan pair')
    for pc,value in profile.items():
        layout.place(data,pc,value)


def link(data):
    layout.board(data)
    panel.install(data)
    defaults.install(data)
    panel.install_lanes(data)
    metadata.install(data)
    entry = routines.install_program(data)
    if data.count(None) != 10:
        raise ValueError('incorrect board layout')
    if hasattr(data,'stage'):
        data.stage='board'
    board_profile(data)
    at = layout.index
    if [i for i,x in enumerate(data) if x is None] != [at(0x180)]:
        raise ValueError('unexpected unassigned controller words')
    if hasattr(data,'stage'):
        data.stage='linker'
    # Resolve the marker from the controller tag. Balance the checksum at
    # 0x180, which sum_image tests and includes in its lower memory pass.
    data[at(0x32c)] = data[at(0x164)]
    data[at(0x5180)] = CONTROLLER_TAG
    data[at(0xfc)] |= CONTROLLER_TAG & 0x3ff
    data[at(0x180)] = 0
    data[at(0x180)] = (0x5a5a5a5a-layout.image_sum(data)) & 0xffffffff
    return entry


def generate():
    data=[None]*4736
    link(data)
    records=expand(struct.pack('<4736I',*data))
    dimensions=pair(panel.SENSE*64,panel.DRIVE*64)
    config = tuning.configure(records, HOST_FORMAT_ID, (4*64)**2, dimensions)
    return records,config



if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    output = parser.parse_args().output
    records, config = generate()
    # Match the two payloads accepted by the F21 driver before installing either.
    if (sha256(records).hexdigest() != '2378ff547c83be65ed4ecf88a57cf6c98fc35c9002759960347aa36c5a53f7c7'
            or sha256(config).hexdigest() != 'fe95968a7913186d5fef5e4062a8f22f8acf1024075e41ba3bc85f3de7c1e9ca'):
        raise ValueError('F21 touchscreen firmware does not match the driver')
    output.mkdir(parents=True, exist_ok=True)
    for name, payload in (('records', records), ('config', config)):
        path = output / f'stock-gsl3680.{name}-le.bin'
        if not path.exists() or path.read_bytes() != payload:
            path.write_bytes(payload)

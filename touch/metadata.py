# SPDX-License-Identifier: GPL-2.0-only
"""Generate F21 controller identification and build metadata, page 163."""
from datetime import datetime
import struct

import layout

# Three base-32 letters per halfword. Preserve the separate high flag
# without assuming a meaning for it or expanding the abbreviations.
LABELS = ('AGL CHM PNO OOP NMR BSI AGN SLP PTR ESD RSB RSU TCT AGR THF '
          'SPF RAA PAN PCD RSD PIT').split()
BUILD = datetime(2018, 1, 8, 14, 24, 29)


def tag(label, flagged):
    if len(label)!=3 or not all('A'<=ch<='Z' for ch in label):
        raise ValueError('expected three uppercase letters')
    value=int(flagged)
    for ch in label:
        value=(value<<5) | (ord(ch)-ord('A'))
    return value


def unpack_tag(value):
    return ''.join(chr(65+((value>>shift)&31)) for shift in (10,5,0)), bool(value&0x8000)


def install(data):
    # Controller words are big endian before the transport serialization.
    def put(address, text):
        for i,(value,) in enumerate(struct.iter_unpack('>I',text)):
            layout.place(data,address+4*i,value)

    put(0x5184,bytes((0xa5,1,5,3,0xa5,0,0,34)))
    put(0x5190,b'LICHIDDI')
    put(0x5198,b''.join(struct.pack('>H',tag(name,name!='OOP')) for name in LABELS)+bytes(2))
    # Match the C compiler date and time formats independently of host locale.
    put(0x51e8,f'Jan {BUILD.day:2} {BUILD.year:04}'.encode('ascii')+bytes(1))
    put(0x51f8,BUILD.strftime('%H:%M:%S').encode('ascii'))

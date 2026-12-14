# SPDX-License-Identifier: GPL-2.0-only
"""Link the F21 controller's calls and dispatch tables in its address space."""
from pages import PAGES

# SPARC format 3, immediate addressing.
def alu(op3, rd, rs1, imm):
    return (2<<30) | (rd<<25) | (op3<<19) | (rs1<<14) | (1<<13) | (imm&8191)


RET = alu(0x38,0,31,8)       # jmpl %i7+8, %g0
RETL = alu(0x38,0,15,8)      # jmpl %o7+8, %g0
RESTORE = (2<<30)|(0x3d<<19)
NOP = 1<<24                 # sethi 0, %g0
# Boot, trap exit, non-returning paths and tail calls have no preceding ret.
EXTRA = (0xd00, 0xd28, 0x1280, 0x3248, 0x3dec, 0x4778)


def index(pc):
    if pc%4 or pc//128 not in PAGES:
        raise ValueError('invalid controller address')
    return PAGES.index(pc//128)*32 + pc%128//4


def call(pc,target):
    if (pc|target)&3 or not -(1<<31)<=target-pc<1<<31:
        raise ValueError('invalid call displacement')
    return (1<<30) | (((target-pc)//4)&0x3fffffff)


def place(data,pc,value):
    i=index(pc)
    if data[i] not in (None,value):
        raise ValueError(f'conflicting layout at {pc:#x}')
    data[i]=value


def labels(data):
    # The first block skips the vector pages at 0xf00 and 0xf80.
    ends=[pc+8 for start,end in ((0xd00,0xf00),(0x1000,0x5180))
          for pc in range(start,end,4) if data[index(pc)] in (RET,RETL)]
    result=sorted(ends+list(EXTRA))
    if len(set(result))!=71 or len(result)!=71 or result[-1]!=0x517c:
        raise ValueError('unexpected procedure boundaries')
    return result


def link(data,edges):
    # Two adjacent tail-call and return paths share this epilogue layout.
    for pc in (0x1a1c,0x29b8):
        for offset,op in enumerate((RESTORE,NOP,RET,RESTORE)):
            place(data,pc-8+offset*4,op)
    entry=labels(data)
    dispatch(data,entry)
    place(data,0xdc,call(0xdc,entry[0]))  # Reset path enters the boot routine.
    seen=set()
    for owner,offset,dest in edges:
        if not (0<=owner<70 and 0<=dest<70 and offset>=0):
            raise ValueError('invalid procedure')
        pc=entry[owner]+4*offset
        if pc>=entry[owner+1] or pc in seen or 0xf00<=pc<0x1000:
            raise ValueError('invalid call site')
        place(data,pc,call(pc,entry[dest]))
        seen.add(pc)
    return entry


def board(data):
    # F21 matrix counts observed twice in the controller and twice on host.
    drive,sense=12,9
    for pc,val in ((5*128+120,drive),(5*128+124,sense),
                   (6*128,drive),(6*128+8,sense),
                   (6*128+36,480),(6*128+40,640)):
        place(data,pc,val)
    pair=(sense<<8)|drive
    place(data,2*128+124,(pair<<16)|pair)
    # Channel numbers are packed as two groups of six nibbles.
    for group in range(2):
        order=0
        for channel in range(group*6,group*6+6):
            order=(order<<4)|channel
        place(data,7*128+120+4*group,order)


def relocate_checksum(values):
    """Fill the last reset immediate using the sum_image coverage ranges."""
    end=values[index(0xff8)]
    slot=index(0xfc)
    if end!=0x517c or values[slot]!=alu(2,1,1,0):
        raise ValueError('incorrect checksum relocation site or program end')
    total=image_sum(values)
    immediate=(0x5a5a5a5a-total)&0xffffffff
    if immediate>0x3ff:
        raise ValueError('checksum does not fit the reset immediate')
    values[slot]|=immediate


def dispatch(data,entry):
    # Primary slots skip the helper at 0x3248, interpolation and two
    # coordinate helpers. Secondary slots have reserved gaps.
    primary=[entry[i] for i in range(42,70) if i not in (46,56,63,64)]
    for slot in range(1,63):
        value=0
        if slot<=len(primary):
            value=primary[slot-1]
        elif slot in (47,48,51,52,54,56,57,61):
            value=entry[34+(47,48,51,52,54,56,57,61).index(slot)]
        elif slot==62:
            value=entry[-1]
        place(data,0xf00+slot*4,value)


def image_sum(values):
    end=values[index(0xff8)]
    total=sum(values[index(pc)] for pc in range(0,0x500,4) if pc not in (0x1fc,0x200))
    total+=sum(values[index(pc)] for pc in range(0xd00,end,4))
    return total&0xffffffff

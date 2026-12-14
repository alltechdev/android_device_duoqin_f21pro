# SPDX-License-Identifier: GPL-2.0-only
"""Assemble named SPARC routines and install only complete procedure ranges."""
from pathlib import Path
import struct
import subprocess
import tempfile

import layout

SOURCE = Path(__file__).with_name('touch.S')

PROCEDURES = {-1:'reset_entry',7:'trap_entry',
              55:'detect_points',58:'adapt_baseline',67:'arm_scans',
              68:'publish_points',69:'signal_frame',
              61:'weighted_centers',62:'update_reference',
              0:'controller_start',1:'init_windows',2:'init_vectors',3:'write_asr19',
              52:'dispatch_filter',54:'scale_thresholds',59:'contact_hold',60:'point_bounds',
              26:'local_peak',30:'follow_sample',36:'sum_image',41:'ring_level',
              47:'peak_resample',48:'range_watch',49:'drift_watch',50:'track_low_cells',
              32:'scan_tick',33:'empty_callback',34:'center_rows',
              11:'read_lane',12:'write_lane',13:'lane_nibble',
              14:'rank_mean',16:'map_lane',17:'adjust_lanes',
              9: 'recent_scan', 23: 'normalize_frame', 35: 'accumulate_frame',
              42: 'sample_frame', 43: 'select_scan_parameter', 44: 'publish_frame',
              45: 'consume_flags', 46: 'scale_frame', 53: 'center_columns',
              5:'write_asi2',21:'service_tag',27:'clear_points',28:'classify_patch',
              63:'nearby_points',64:'probe_cross',65:'track_points',66:'service_request',
              4:'delay_ticks',18:'apply_pairs',19:'reset_scan_state',20:'start_panel',31:'drive_line',
              10:'write_groups',15:'write_lanes',37:'subtract_frames',38:'choose_frame',40:'lane_variation',
              6:'sort_samples', 39:'weak_cell', 8:'program_count', 22:'clear_frame', 24:'copy_frame', 25:'distance2',
              29:'compact_points', 51:'group_score', 56:'edge_gain', 57:'extend_grid'}


def bounds(entry,i):
    if i==-1:
        return 0,0x100
    if i==7:
        # The preceding gap contains eight padding words and dispatch tables.
        return 0x1000,entry[8]
    return entry[i:i+2]


def build_program():
    with tempfile.TemporaryDirectory() as tmp:
        obj=Path(tmp)/'touch.o'
        binary=Path(tmp)/'text.bin'
        subprocess.run(['llvm-mc','-triple=sparc','-filetype=obj',SOURCE,'-o',obj],check=True)
        # Raw section extraction cannot resolve symbolic high/low addresses.
        report=subprocess.check_output(['llvm-readobj','--relocations',obj],text=True)
        if report.partition('Relocations [')[2].strip()!=']':
            raise ValueError('unexpected SPARC relocation or unreadable report')
        listing=subprocess.check_output(['llvm-nm','-S',obj],text=True)
        symbols={}
        for line in listing.splitlines():
            start,size,kind,name=line.split()
            if kind=='t':
                symbols[name]=(int(start,16),int(size,16))
        subprocess.run(['llvm-objcopy','-O','binary','--only-section=.text',obj,binary],check=True)
        image=binary.read_bytes()
    # Recover all boundaries from the assembled symbols. Index 7 in the
    # historical call manifest includes padding and the vector table.
    entry=[symbols[PROCEDURES[i]][0] for i in range(70)]+[len(image)]
    entry[7]=0xee0
    if entry[0]!=0xd00 or entry[-1]!=0x517c or entry!=sorted(set(entry)):
        raise ValueError('invalid controller section boundaries')
    output={}
    for i,name in PROCEDURES.items():
        start,end=bounds(entry,i)
        if symbols.get(name)!=(start,end-start) or end>len(image):
            raise ValueError('incorrect routine extent: '+name)
        for pc in range(start,end,4):
            output[pc]=struct.unpack_from('>I',image,pc)[0]
    return entry,output


def install_program(data):
    """Populate all executable, vector and padding pages from empty slots."""
    entry,code=build_program()
    for pc,word in code.items():
        layout.place(data,pc,word)
    finish_program(data,entry)
    return entry


def finish_program(data,entry):
    if hasattr(data,'stage'):
        data.stage='linker'
    layout.dispatch(data,entry)
    for pc in (*range(0xee0,0xf00,4),entry[-1]):
        layout.place(data,pc,0)
    for pc in (0xf00,0xffc):
        layout.place(data,pc,0x5a5a0000|pc)

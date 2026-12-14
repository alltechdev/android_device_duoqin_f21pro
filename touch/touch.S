! SPDX-License-Identifier: GPL-2.0-only
! F21 controller routines. Addresses are byte offsets in controller RAM.
! Delay slots are indented one extra level. Only named routines are linked.
.text
.set SIGNAL_LEFT, 0x560
.set LAST_COUNT, 0x568
.set ADAPT_TICKS, 0x6d4
.set STRONG_COUNT, 0x530
.set PEAK_HOLD, 0x6e4
.set STRONG_HOLD, 0x6f8
.set PEAK_CUTOFF, 0x474
.set SMOOTH_SCORE, 0x550
.set ADAPT_PERIODS, 0x314
.set RISE_SHIFTS, 0x34c
.set FALL_SHIFTS, 0x30c
.set FRAME_COLS, 0x17c
.set FRAME_ROWS, 0x17d
.set REFERENCE_TIMER, 0x658
.set PREVIOUS_CENTERS, 0x610
.set FILTER_FN, 0xfbc
.set FRAME_GAIN, 0x56c
.set WORK_LIMIT, 0x51c
.set LEVEL_FACTORS, 0x3b6
.set HOLD_FRAMES, 0x208
.set HOLD_LEFT, 0x558
.set SUM_MARK, 0x5a5a5a5a
.set IMAGE_END, 0xff8
.set RING_GAIN, 0x24c
.set RING_HIGH, 0x24d
.set RING_LOW, 0x24f
.set RING_LEVEL, 0x59c
.set CHECK_INTERVAL, 0x310
.set DRIFT_STREAK, 0x6ec
.set DRIFT_TICKS, 0x6f0
.set RANGE_TICKS, 0x6f4
.set TOLERANCES, 0x364
.set COLUMN_MAP, 0x380
.set LANE_LIMIT, 0x274
.set SAMPLE_LIMIT, 0x27c
.set PEAK_MIN, 0x460
.set PEAK_COUNTS, 0x464
.set EXTRA_SCANS, 0x468
.set PEAK_GAINS, 0x278
.set LOW_CELLS, 0x828
.set LOW_ROW, LOW_CELLS+1
.set LOW_AGE, LOW_CELLS+2
.set LOW_THRESHOLDS, 0x210
.set MIN_AGES, 0x3cc
.set LOW_LIMITS, 0x3ce
.set PHASE, 0x500
.set PIPELINE, 0xf04
.set INIT_FN, 0xfcc
.set READY_FN, 0xfd8
.set ROW_RANKS, 0x350
.set COLUMN_LISTS, 0x440
.set ROW_FLOOR, 0x1ae
.set ROW_GAINS, 0x2af
.set BANKS, 0x3d4
.set TARGET_LEVEL, 0x348
.set ROW_LAST, 0x3d8
.set ROW_FIRST, 0x3da
.set RANK_LAST, 0x3e8
.set RANK_FIRST, 0x3ea
.set HALF_LANES, 0x7fff7fff
.set FRAME_NUMBER, 0x540
.set PERIOD, 0x554
.set DEFER, 0x584
.set PENDING, 0x588
.set BACKUP_DELAY, 0x58c
.set FRAME_PTR, 0x590
.set SAMPLES, 0x594
.set BACKUP_COUNT, 0x598
.set COL_COUNT, 0x17e
.set OPTIONS, 0x3c8
.set ACCUMULATE_FN, 0xfc0
.set SUBTRACT_FN, 0xfd0
.set LEVELS, 0x520
.set TRACKS, 0x760
.set SPECIAL_POINT, 0x55c
.set TRACK_STATE, 0x690
.set REQUEST_RESCAN, 0x20000
.set GRID, 0x63a0
.set DRIVE, 0x300
.set SENSE, 0x308
.set LAST_CELL, 12*9-1
.set POINT_COUNT, 0x514
.set POINTS, 0x710
.set META, POINTS+10*4
.set PERIPH, 0xff080000
.set SCALE, 0x1fc
.set SYSTEM, 0xff000000
.set CONTROL, 0xff060000
.set SCAN, 0xff050000
.set GATE, 0xff030000
.set PORT, 0xff020000
.set AUX, 0xff070000
.set ALT_MARK, 0xa5a55a5a
.set PAIR_TABLE, 0x480
.set SAVED_FLAGS, 0x508
.set SHADOW, 0x5b0
.set PULSE_TICKS, 0x320
.set PULSE_ENABLE, 0x31c
.set IDLE_LEVEL, 0x318
.set FLAGS, 0x548
.set HISTORY, 0x654
.set VALID, 0x50c
.set REQUEST, 0x54c
.set RAW_STRIDE, 0x47c
.set RAW_ROWS, 0x2f8
.set SAVE_MARK, 0x5a5aa5a5
.set ACTIVE, 0x6040
.set SETTINGS, 0x6520


! Reset code occupies the two low pages. Set up the gate and clear the
! visible window before installing a stack below the program.
.org 0
reset_entry:
    nop
    nop
    nop
    sethi %hi(GATE), %l1
    or %l1, 4, %l1
    mov 0, %l2
    st %l2, [%l1]
    sethi %hi(GATE), %l1
    or %l1, 16, %l1
    sethi %hi(65535), %l2
    or %l2, %lo(65535), %l2
    st %l2, [%l1]
    nop
    mov 0xe0, %g1
    wr %g0, %g1, %psr
    nop
    nop
    mov 15, %l2
    sta %l2, [%g0 + %g0] 2
    nop
    mov %g0, %l0
    mov %g0, %l1
    mov %g0, %l2
    mov %g0, %l3
    mov %g0, %l4
    mov %g0, %l5
    mov %g0, %l6
    mov %g0, %l7
    mov %g0, %o0
    mov %g0, %o1
    mov %g0, %o2
    mov %g0, %o3
    mov %g0, %o4
    mov %g0, %o5
    mov %g0, %o6
    mov %g0, %o7
    mov %g0, %g2
    nop
    nop
    mov %g0, %g1
    wr %g0, %g1, %wim
    mov %g0, %g1
    wr %g0, %g1, %tbr
    wr %g0, %g0, %y
    nop
    nop
    nop
    mov 0xcfc, %fp
    mov 0xcf8, %sp
    nop
    nop
    sethi %hi(0x41000f), %l3
    or %l3, %lo(0x41000f), %l3
    sta %l3, [%g0 + %g0] 2
    nop
    call controller_start
     nop
.Lreset_wait:
    nop
    ba .Lreset_wait
     nop
! Unreachable marker pair. The linker fills the low ten bits of the
! second immediate after the board values are known.
    sethi %hi(0x5a5a1053), %g1
    or %g1, %lo(0x5a5a1053), %g1
    sethi %hi(0xa5a51400), %g1
    or %g1, 0, %g1
.size reset_entry, .-reset_entry

! Install trap state before starting the panel. The annulled back edge
! skips the first instruction of init_windows.
.org 0xd00
controller_start:
    save %sp, -0x68, %sp
    call init_vectors
     nop
    call init_windows
     nop
    call start_panel
     nop
.Lcontroller_start_idle:
    call write_asr19
     nop
    ba,a .Lcontroller_start_idle
.size controller_start, .-controller_start

! Mark register window zero invalid. Allow three instructions for the write.
.org 0xd28
init_windows:
    mov 1, %g1
    wr %g1, %g0, %wim
    nop
    nop
    nop
    retl
     nop
.size init_windows, .-init_windows

! Initialize implementation-specific ASR17 and point TBR to the trap table.
.org 0xd44
init_vectors:
    sethi %hi(0x2342), %g1
    or %g1, 0x342, %g1
    wr %g1, %g0, %asr17
    sethi %hi(0x1000), %g1
    or %g1, 0, %g1
    wr %g1, %g0, %tbr
    nop
    nop
    nop
    retl
     nop
.size init_vectors, .-init_vectors

! Clear implementation-specific ASR19 once per idle iteration.
.org 0xd70
write_asr19:
    nop
    nop
    nop
    wr %g0, %g0, %asr19
    nop
    nop
    nop
    retl
     nop
.size write_asr19, .-write_asr19

! Wait for the requested number of iterations. The loop is bypassed at zero.
.org 0xd94
delay_ticks:
    cmp %o0, 0
    be .Ldelay_done
     nop
.Ltick:
    nop
    addcc %o0, -1, %o0
    bne .Ltick
     nop
.Ldelay_done:
    retl
     nop
.size delay_ticks, .-delay_ticks

! Controller-specific store through alternate address space 2.
! This privileged instruction is outside the user-mode QEMU tests.
.org 0xdb8
write_asi2:
    nop
    sethi %hi(0x410000), %g2
    or %g2, 0xf, %g2
    sta %g2, [%g0 + %g0] 2
    nop
    retl
     nop
.size write_asi2, .-write_asi2

! In-place signed quicksort. Used with short vectors of sensor readings.
! Pending inclusive [low, high] pairs live on the local stack, indexed
! relative to %i0. %o4 is the top index (-1 means no pending work).
.org 0xdd4
sort_samples:
    save %sp, -248, %sp
    add %i1, -1, %i1
    mov %i0, %o3
    st %i1, [%fp-148]
    st %g0, [%fp-152]
    mov 0, %o4
    add %fp, -8, %i0
    ld [%i0-144], %o2
.Lpop:
    ld [%i0-140], %o5
    mov %o2, %i4
    add %o4, -1, %o4
    add %i0, -8, %i0
    cmp %o2, %o5
    bge .Lpending
     mov %o5, %i3
    sll %o2, 2, %i5
    sll %o5, 2, %g1
    add %i5, %o3, %i1
    add %g1, %o3, %i2
    ld [%o3+%i5], %o7
! Keep the first element as pivot. Alternate filling the left and right
! holes until the two cursors meet.
.Lright:
    cmp %i4, %i3
.Lscan:
    bge .Lmeet
     nop
    ld [%i2], %g1
    cmp %g1, %o7
    ble .Lfill_left
     cmp %i4, %i3
    add %i3, -1, %i3
    ba .Lright
     add %i2, -4, %i2
.Lfill_left:
    bge .Lmeet
     cmp %i4, %i3
    ld [%i2], %g1
    st %g1, [%i1]
    add %i4, 1, %i4
.Lleft:
    cmp %i4, %i3
    bge .Lmeet
     add %i1, 4, %i1
    ld [%i1], %g1
    cmp %g1, %o7
    bl,a .Lleft
     add %i4, 1, %i4
    cmp %i4, %i3
    bge .Lmeet
     nop
    st %g1, [%i2]
    add %i3, -1, %i3
    add %i2, -4, %i2
    cmp %i4, %i3
.Lmeet:
    bne .Lscan
     cmp %i4, %i3
! Restore the pivot. Push both partitions, right side processed first.
    add %i0, 8, %i0
    add %i4, -1, %g1
    st %g1, [%i0-140]
    st %o2, [%i0-144]
    sll %i4, 2, %g1
    add %i0, 8, %i0
    st %o7, [%o3+%g1]
    add %i4, 1, %i5
    st %i5, [%i0-144]
    st %o5, [%i0-140]
    add %o4, 2, %o4
.Lpending:
    cmp %o4, -1
    bg,a .Lpop
     ld [%i0-144], %o2
    ret
     restore
.size sort_samples, .-sort_samples

! Decode the trap type from TBR. Window rotation is modulo three.
.org 0x1000
trap_entry:
    rd %tbr, %g1
    and %g1, 0xff0, %g1
    srl %g1, 4, %g1
    cmp %g1, 5
    be .Ltrap_entry_spill
     nop
    cmp %g1, 6
    be .Ltrap_entry_fill
     nop
    cmp %g1, 0x15
    be .Ltrap_entry_scan
     nop
    cmp %g1, 0x2a
    be .Ltrap_entry_skip
     nop
    cmp %g1, 0x18
    be .Ltrap_entry_ack
     nop
! Unknown trap. Report the trap number and pulse the output line.
    sethi %hi(CONTROL), %g3
    or %g3, 0x3c, %g3
    sethi %hi(0x5a5a0000), %g2
    add %g1, %g2, %g2
    st %g2, [%g3]
    sethi %hi(SYSTEM), %g3
    or %g3, 0x20, %g3
    mov 1, %g2
    st %g2, [%g3]
    sethi %hi(0x3000), %g2
    nop
.Ltrap_entry_delay:
    nop
    addcc %g2, -1, %g2
    bne .Ltrap_entry_delay
     nop
    nop
    sethi %hi(SYSTEM), %g3
    or %g3, 0x20, %g3
    mov 0, %g2
    st %g2, [%g3]
    nop
    nop
    jmp %l1
     rett %l2
     nop
! Rotate WIM right and spill the sixteen local and incoming registers.
.Ltrap_entry_spill:
    rd %wim, %l3
    sll %l3, 2, %l4
    srl %l3, 1, %l3
    or %l3, %l4, %l3
    and %l3, 7, %l3
    wr %g0, %g0, %wim
    nop
    nop
    save %g0, %g0, %g0
    std %l0, [%sp+0]
    std %l2, [%sp+8]
    std %l4, [%sp+16]
    std %l6, [%sp+24]
    std %i0, [%sp+32]
    std %i2, [%sp+40]
    std %i4, [%sp+48]
    std %i6, [%sp+56]
    restore
    wr %l3, %g0, %wim
    nop
    nop
    jmp %l1
     rett %l2
     nop
! Rotate WIM left and reload the saved window.
.Ltrap_entry_fill:
    rd %wim, %l3
    srl %l3, 2, %l4
    sll %l3, 1, %l3
    or %l3, %l4, %l3
    and %l3, 7, %l3
    wr %g0, %g0, %wim
    nop
    nop
    restore
    restore
    ldd [%sp+0], %l0
    ldd [%sp+8], %l2
    ldd [%sp+16], %l4
    ldd [%sp+24], %l6
    ldd [%sp+32], %i0
    ldd [%sp+40], %i2
    ldd [%sp+48], %i4
    ldd [%sp+56], %i6
    save %g0, %g0, %g0
    save %g0, %g0, %g0
    wr %l3, %g0, %wim
    nop
    nop
    jmp %l1
     rett %l2
     nop
    nop
! Acknowledge the scan interrupt, enable traps and advance one tick.
.Ltrap_entry_scan:
    mov 0x10, %g1
    sethi %hi(GATE), %l3
    or %l3, 0x10, %l3
    st %g1, [%l3]
    nop
    sethi %hi(GATE), %g1
    or %g1, 4, %g1
    mov 0, %l3
    st %l3, [%g1]
    nop
    nop
    nop
    mov 0x20, %l3
    rd %psr, %g1
    or %g1, %l3, %g1
    wr %g1, %g0, %psr
    nop
    call scan_tick
     nop
    nop
    nop
! Reload the interrupted context, then clear the trap-enable bit.
    rd %wim, %l3
    srl %l3, 2, %l4
    sll %l3, 1, %l3
    or %l3, %l4, %l3
    and %l3, 7, %l3
    wr %g0, %g0, %wim
    nop
    restore
    ldd [%sp+0], %l0
    ldd [%sp+8], %l2
    ldd [%sp+16], %l4
    ldd [%sp+24], %l6
    ldd [%sp+32], %i0
    ldd [%sp+40], %i2
    ldd [%sp+48], %i4
    ldd [%sp+56], %i6
    save %g0, %g0, %g0
    wr %l3, %g0, %wim
    nop
    mov 0x20, %l3
    rd %psr, %g1
    andn %g1, %l3, %g1
    wr %g1, %g0, %psr
    nop
    sethi %hi(GATE), %g1
    or %g1, 4, %g1
    mov -1, %l3
    st %l3, [%g1]
    nop
    nop
    nop
    jmp %l1
     rett %l2
     nop
.Ltrap_entry_ack:
    mov 0x80, %g1
    sethi %hi(GATE), %l3
    or %l3, 0x10, %l3
    st %g1, [%l3]
    nop
    jmp %l1
     rett %l2
     nop
! Resume at the next instruction.
.Ltrap_entry_skip:
    jmp %l2
     rett %l2+4
     nop
.size trap_entry, .-trap_entry

! Pack three peripheral registers from the requested count in %o0.
! Apply a rounded Q12 gain if present. With no gain, only revision
! 0x114 takes the signed 841/1024 correction, rounded toward zero.
.org 0x1280
program_count:
    ld [%g0+SCALE], %o5
    smul %o0, %o5, %g1
    cmp %o5, 0
    be .Lrevision
     add %g1, 2048, %g1
    ba .Lpack
     srl %g1, 12, %o0
.Lrevision:
    sethi %hi(PERIPH), %g1
    smul %o0, 841, %o4
    or %g1, 0x54, %g1
    sra %o4, 31, %o5
    ld [%g1], %g1
    and %g1, 511, %g1
    srl %o5, 22, %o5
    cmp %g1, 0x114
    bne .Lpack
     add %o4, %o5, %o4
    sra %o4, 10, %o0
.Lpack:
    sethi %hi(PERIPH), %o5
    sll %o0, 16, %o2
    add %o0, 1, %g1
    sll %o0, 4, %o4
    or %o5, 0x8c, %o1
    or %o5, 0x84, %o3
    sll %g1, 16, %g1
    add %o2, %o4, %o4
    st %o4, [%o3]
    add %g1, %o0, %g1
    or %o5, 0x88, %o5
    add %g1, 2, %g1
    st %o2, [%o5]
    retl
     st %g1, [%o1]
.size program_count, .-program_count

! Return the previous entry of the four-pointer scan ring.
.org 0x1304
recent_scan:
    sethi %hi(SCAN), %o5
    or %o5, 0x48, %g1
    lduh [%g1], %g1
    add %g1, 3, %g1
    and %g1, 3, %g1
    sll %g1, 2, %g1
    or %o5, 0x80, %o5
    retl
     ld [%g1+%o5], %o0
.size recent_scan, .-recent_scan

! Distribute four consecutive groups of six words to panel destinations.
.set GROUP_DEST, 0x3a4
.org 0x1328
write_groups:
    mov 0, %o2
    mov 0, %o3
    sll %o3, 2, %g1
.Ldestination:
    ld [%g1+GROUP_DEST], %o1
    mov 0, %o4
.Lgroup_word:
    sll %o4, 2, %g1
    sll %o2, 2, %o5
    ld [%o0+%o5], %o5
    add %o4, 1, %o4
    st %o5, [%o1+%g1]
    cmp %o4, 5
    ble .Lgroup_word
     add %o2, 1, %o2
    add %o3, 1, %o3
    cmp %o3, 3
    ble .Ldestination
     sll %o3, 2, %g1
    retl
     nop
.size write_groups, .-write_groups

! Read one byte from a six-word shadow bank, low byte first.
.org 0x1374
read_lane:
    add %o0, %o0, %g1
    add %g1, %o0, %g1
    srl %o1, 2, %o5
    add %g1, %g1, %g1
    add %g1, %o5, %g1
    sll %g1, 2, %g1
    and %o1, 3, %o1
    sll %o1, 3, %o1
    ld [%g1+SHADOW], %o0
    srl %o0, %o1, %o0
    retl
     and %o0, 0xff, %o0
.size read_lane, .-read_lane

! Replace one lane and mirror the complete word to the bank destination.
! Input %o2 must already fit into eight bits.
.org 0x13a4
write_lane:
    add %o0, %o0, %o5
    add %o5, %o0, %o5
    srl %o1, 2, %o3
    add %o5, %o5, %o5
    add %o5, %o3, %o5
    and %o1, 3, %o1
    sll %o5, 2, %o5
    sll %o1, 3, %o1
    mov 0xff, %g1
    ld [%o5+SHADOW], %o4
    sll %g1, %o1, %g1
    andn %o4, %g1, %g1
    sll %o2, %o1, %o2
    or %g1, %o2, %g1
    st %g1, [%o5+SHADOW]
    sll %o0, 2, %o0
    ld [%o0+GROUP_DEST], %o5
    sll %o3, 2, %o3
    retl
     st %g1, [%o5+%o3]
.size write_lane, .-write_lane

! Read one of six selectors from peripheral offset 8, high nibble first.
.org 0x13f4
lane_nibble:
    mov 5, %g1
    sethi %hi(PERIPH), %o5
    sub %g1, %o0, %g1
    or %o5, 8, %o5
    sll %g1, 2, %g1
    ld [%o5], %o0
    srl %o0, %g1, %o0
    retl
     and %o0, 0xf, %o0
.size lane_nibble, .-lane_nibble

! Gather a column of packed unsigned samples. Swap adjacent halfword
! indices to compensate for word order. Average an inclusive rank interval.
.org 0x1418
rank_mean:
    save %sp, -0xb0, %sp
    sll %i0, 2, %l0
    lduh [%l0+ROW_FIRST], %o5
    lduh [%l0+ROW_LAST], %o3
    ld [%g0+RAW_STRIDE], %g1
    sub %o3, %o5, %i0
    smul %o5, %g1, %g1
    xor %i1, 1, %i1
    addcc %i0, 1, %o1
    be .Lrank_mean_sort
     add %g1, %i1, %o5
    mov %o1, %i0
    add %fp, -0x50, %o4
.Lrank_mean_gather:
    add %o5, %o5, %g1
    lduh [%i2+%g1], %g1
    st %g1, [%o4]
    ld [%g0+RAW_STRIDE], %g1
    add %o5, %g1, %o5
    addcc %i0, -1, %i0
    bne .Lrank_mean_gather
     add %o4, 4, %o4
.Lrank_mean_sort:
    call sort_samples
     add %fp, -0x50, %o0
    lduh [%l0+RANK_FIRST], %o5
    lduh [%l0+RANK_LAST], %o3
    cmp %o5, %o3
    mov 0, %o1
    bgu .Lrank_mean_divide
     mov %o5, %i0
    sll %o5, 2, %g1
    add %g1, %fp, %g1
    add %g1, -0x50, %o4
.Lrank_mean_sum:
    ld [%o4], %g1
    add %i0, 1, %i0
    add %o1, %g1, %o1
    cmp %i0, %o3
    bleu .Lrank_mean_sum
     add %o4, 4, %o4
.Lrank_mean_divide:
    sub %o3, %o5, %i0
    add %i0, 1, %i0
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %o1, %i0, %i0
    ret
     restore
.size rank_mean, .-rank_mean

! Expand 18 unsigned panel halfwords to 32-bit peripheral writes.
.org 0x14d4
write_lanes:
    sethi %hi(PERIPH), %g1
    or %g1, 0xa0, %o3
    mov 0, %o4
.Llane_word:
    sll %o4, 2, %g1
    add %o4, %o4, %o5
    lduh [%o5+0x400], %o5
    add %o4, 1, %o4
    cmp %o4, 17
    ble .Llane_word
     st %o5, [%g1+%o3]
    retl
     nop
.size write_lanes, .-write_lanes

! Split the columns into two halves selecting even and odd lanes.
.org 0x1504
map_lane:
    save %sp, -0x68, %sp
    ld [%g0+RAW_STRIDE], %g1
    srl %g1, 1, %g1
    cmp %i0, %g1
    bcc .Lmap_lane_odd
     mov %i0, %o0
    call lane_nibble
     nop
    ba .Lmap_lane_done
     add %o0, %o0, %i0
.Lmap_lane_odd:
    call lane_nibble
     sub %i0, %g1, %o0
    add %o0, %o0, %o0
    add %o0, 1, %i0
.Lmap_lane_done:
    ret
     restore
.size map_lane, .-map_lane

! Adjust each bank using successive bit trials and a final comparison
! against the saved measurement. Grid scratch advances 16 bytes per lane.
.org 0x1544
adjust_lanes:
    save %sp, -0x68, %sp
    mov 0, %l3
    ld [%g0+BANKS], %g1
    cmp %l3, %g1
    bcc .Ladjust_lanes_done
     ld [%g0+TARGET_LEVEL], %l1
    mov 0, %l5
.Ladjust_lanes_bank:
    ld [%g0+RAW_STRIDE], %g1
    cmp %l5, %g1
    bcc,a .Ladjust_lanes_next_bank
     add %l3, 1, %l3
    sll %l3, 2, %l4
.Ladjust_lanes_lane:
    sethi %hi(GRID), %g1
    or %g1, 0x3a0, %g1
    add %l4, %g1, %l7
    call map_lane
     mov %l5, %o0
    mov %o0, %l6
    mov %l3, %o0
    call read_lane
     mov %l6, %o1
    cmp %i0, 0
    bne .Ladjust_lanes_measure
     mov %o0, %l0
    ba .Ladjust_lanes_trial
     mov 0, %l0
.Ladjust_lanes_measure:
    call recent_scan
     nop
    mov %o0, %o2
    mov %l3, %o0
    call rank_mean
     mov %l5, %o1
    cmp %i0, 7
    bgu .Ladjust_lanes_fine
     mov %o0, %l2
! Pass zero starts with bit 7 set. Later passes can undo the previous bit.
.Ladjust_lanes_trial:
    cmp %l2, %l1
    ble .Ladjust_lanes_set_bit
     mov 7, %o5
    mov 8, %o5
    sub %o5, %i0, %o5
    mov 1, %g1
    sll %g1, %o5, %g1
    andn %l0, %g1, %l0
    mov 7, %o5
.Ladjust_lanes_set_bit:
    sub %o5, %i0, %o5
    mov 1, %g1
    sll %g1, %o5, %g1
    or %l0, %g1, %l0
.Ladjust_lanes_fine:
    cmp %i0, 9
    be .Ladjust_lanes_compare
     xor %i0, 8, %g1
    cmp %g0, %g1
    subx %g0, -1, %o5
    cmp %l2, %l1
    bg .Ladjust_lanes_check
     mov 1, %g1
    mov 0, %g1
.Ladjust_lanes_check:
    andcc %o5, %g1, %g0
    be .Ladjust_lanes_increment
     cmp %i0, 8
! Subtract one when the previous absolute error was smaller.
.Ladjust_lanes_compare:
    ld [%l7], %g1
    cmp %g1, %l1
    bgu .Ladjust_lanes_current_error
     sub %g1, %l1, %o5
    sub %l1, %g1, %o5
.Ladjust_lanes_current_error:
    cmp %l2, %l1
    bg .Ladjust_lanes_choose
     sub %l2, %l1, %g1
    sub %l1, %l2, %g1
.Ladjust_lanes_choose:
    cmp %o5, %g1
    subx %l0, 0, %l0
    ba .Ladjust_lanes_store
     mov 0, %l2
.Ladjust_lanes_increment:
    bne,a .Ladjust_lanes_commit
     st %l2, [%l7]
! Keep a saturated byte at 255.
    cmp %l0, 0xfe
    ble,a .Ladjust_lanes_store
     add %l0, 1, %l0
.Ladjust_lanes_store:
    st %l2, [%l7]
.Ladjust_lanes_commit:
    mov %l6, %o1
    mov %l0, %o2
    call write_lane
     mov %l3, %o0
    add %l5, 1, %l5
    ld [%g0+RAW_STRIDE], %g1
    cmp %l5, %g1
    bcs .Ladjust_lanes_lane
     add %l4, 0x10, %l4
    add %l3, 1, %l3
.Ladjust_lanes_next_bank:
    ld [%g0+BANKS], %g1
    cmp %l3, %g1
    bcs .Ladjust_lanes_bank
     mov 0, %l5
.Ladjust_lanes_done:
    ret
     restore
.size adjust_lanes, .-adjust_lanes

! Apply up to sixteen address/value pairs. A zero argument walks backwards.
! Stop at the first -16 address without loading its value.
.org 0x16c0
apply_pairs:
    mov 0, %o4
    mov 0x1e, %o3
.Lpair_index:
    cmp %o0, 0
    bne .Lselect_pair
     mov %o4, %g1
    sub %o3, %o4, %g1
.Lselect_pair:
    sll %g1, 2, %g1
    ld [%g1+PAIR_TABLE], %o5
    cmp %o5, -0x10
    be .Lpairs_end
     add %o4, 2, %o4
    ld [%g1+PAIR_TABLE+4], %g1
    cmp %o4, 0x1f
    ble .Lpair_index
     st %g1, [%o5]
.Lpairs_end:
    retl
     nop
.size apply_pairs, .-apply_pairs

! Clear transient scan state and restore selected history. A negative mode
! selects startup. Nonnegative modes preserve the low request bits.
.org 0x1704
reset_scan_state:
    save %sp, -0x68, %sp
    ld [%g0+SAVED_FLAGS], %o5
    sethi %hi(SYSTEM), %g1
    and %o5, %g1, %o5
    sethi %hi(CONTROL), %o3
    sethi %hi(0x80808080), %g1
    or %g1, 0x80, %g1
    or %o3, 0x38, %o4
    st %g1, [%o4]
    sethi %hi(0x5a000000), %g1
    cmp %o5, %g1
    st %g0, [%o3]
    mov 0, %l3
    bne .Lreset_mode
     mov 0, %l4
! Merge the saved flag halfword only when its tag is present.
    sethi %hi(65535), %g1
    ld [%g0+FLAGS], %o5
    or %g1, %lo(65535), %g1
    and %o5, %g1, %o5
    ld [%g0+SAVED_FLAGS], %o4
    sethi %hi(0xffff0000), %g1
    and %o4, %g1, %o4
    or %o5, %o4, %o5
    st %o5, [%g0+FLAGS]
.Lreset_mode:
    cmp %i0, 0
    bge .Lstate_bounds
     sethi %hi(ALT_MARK), %o5
    sethi %hi(0xff010000), %o5
    ld [%g0+FLAGS], %g1
    and %g1, %o5, %g1
    sethi %hi(0x5a010000), %o5
    cmp %g1, %o5
    be,a .Lcheck_age
     mov 1, %l3
.Lcheck_age:
    ld [%g0+HISTORY], %o5
    ld [%g0+0x1dc], %g1
    cmp %o5, %g1
    bcc .Lstate_bounds
     sethi %hi(ALT_MARK), %o5
    sethi %hi(SAVE_MARK), %g1
    ld [%g0+VALID], %o5
    or %g1, %lo(SAVE_MARK), %g1
    cmp %o5, %g1
    be .Lcheck_request
     sethi %hi(ALT_MARK), %g1
    or %g1, %lo(ALT_MARK), %g1
    cmp %o5, %g1
    bne .Lstate_bounds
     sethi %hi(ALT_MARK), %o5
! Save the active frame and 24 settings before clearing state.
.Lcheck_request:
    ld [%g0+REQUEST], %g1
    andcc %g1, 4, %g0
    bne,a .Lbackup
     mov 1, %l4
.Lbackup:
    sethi %hi(ACTIVE), %o0
    or %o0, 0x1f0, %o1
    call copy_frame
     or %o0, 0x40, %o0
    sethi %hi(SETTINGS), %g1
    or %g1, 0x120, %o3
    mov 0, %o4
.Lsave_settings:
    sll %o4, 2, %o5
    add %o4, 1, %o4
    ld [%o5+SHADOW], %g1
    cmp %o4, 0x17
    bleu .Lsave_settings
     st %g1, [%o5+%o3]
    sethi %hi(ALT_MARK), %o5
.Lstate_bounds:
    cmp %g0, %l3
    xnor %g0, %i0, %g1
    or %o5, %lo(ALT_MARK), %l2
    addx %g0, 0, %o1
    srl %g1, 0x1f, %g1
    sethi %hi(SAVE_MARK), %o5
    or %o5, %lo(SAVE_MARK), %l1
    or %g1, %o1, %o0
    ld [%g0+REQUEST], %o7
    ld [%g0+FLAGS], %l0
! Visit every word in [0x500,0x868). Preserve the marked sample area
! and history independently. Unsigned comparisons handle the lower bounds.
    mov 0x500, %o4
    ld [%g0+VALID], %g1
.Lstate_loop:
    add %o4, -0x5b0, %o3
    xor %o4, 0x50c, %o2
    cmp %g1, %l2
    be .Lretain_samples
     xor %g1, %l1, %o5
    cmp %g0, %o5
    subx %g0, -1, %g1
    orcc %g1, %o1, %g0
    be .Lcheck_history
     cmp %o0, 0
.Lretain_samples:
    cmp %o3, 0xe0
    addx %g0, 0, %o5
    cmp %g0, %o2
    subx %g0, -1, %g1
    orcc %o5, %g1, %g0
    bne,a .Lnext_state
     add %o4, 4, %o4
    cmp %o0, 0
.Lcheck_history:
    be .Lzero_state
     add %o4, -0x690, %g1
    cmp %g1, 0x3f
    bleu,a .Lnext_state
     add %o4, 4, %o4
.Lzero_state:
    st %g0, [%o4]
    add %o4, 4, %o4
.Lnext_state:
    cmp %o4, 0x867
    bleu,a .Lstate_loop
     ld [%g0+VALID], %g1
    cmp %i0, 0
    bl .Lseed_history
     sethi %hi(65535), %g1
    or %g1, %lo(65535), %g1
    and %o7, %g1, %g1
    ba .Lrequest_mode
     st %g1, [%g0+REQUEST]
.Lseed_history:
    lduh [%g0+0x2d4], %g1
    sll %g1, 0x10, %g1
    st %g1, [%g0+0x690]
    cmp %i0, 0
.Lrequest_mode:
    bge,a .Lsample_period
     ld [%g0+0x3c8], %g1
    ld [%g0+REQUEST], %g1
    add %l4, %l4, %o5
    and %g1, -3, %g1
    or %g1, %o5, %g1
    st %g1, [%g0+REQUEST]
    ld [%g0+0x3c8], %g1
.Lsample_period:
    ld [%g0+FLAGS], %o5
    srl %g1, 0x12, %g1
    and %g1, 0x200, %g1
    and %o5, -0x201, %o5
    or %o5, %g1, %o5
! The secondary interval is the base plus half the base, rounded down.
    ld [%g0+0x334], %o3
    add %o3, 1, %o3
    sethi %hi(PERIPH), %g1
    srl %o3, 1, %o4
    or %g1, 0x54, %g1
    ld [%g1], %g1
    add %o3, %o4, %o4
    st %o4, [%g0+0x58c]
    cmp %g1, 0x114
    st %o5, [%g0+FLAGS]
    st %o3, [%g0+0x554]
    st %o3, [%g0+0x588]
    ld [%g0+0x344], %g1
    bne .Lnormal_period
     srl %l0, 0x18, %o4
! Revision 0x114 uses two copies of a rounded 90/128 scale.
    and %g1, 0xff, %g1
    smul %g1, 0x5a, %g1
    add %g1, 0x40, %g1
    srl %g1, 7, %g1
    sll %g1, 0x10, %o5
    add %o5, %g1, %o5
    ba .Lwrite_period
     st %o5, [%g0+0x570]
.Lnormal_period:
    st %g1, [%g0+0x570]
.Lwrite_period:
    sethi %hi(PERIPH), %o3
    ld [%g0+0x570], %o5
    or %o3, 0x30, %g1
    st %o5, [%g1]
    cmp %o4, 0x5a
    bne .Lrestore_mode
     st %o5, [%g0+0x57c]
    sethi %hi(65535), %o5
    ld [%g0+FLAGS], %g1
    or %o5, %lo(65535), %o5
    and %g1, %o5, %g1
    sethi %hi(0xffff0000), %o5
    and %l0, %o5, %o5
    or %g1, %o5, %g1
    st %g1, [%g0+FLAGS]
.Lrestore_mode:
    cmp %l3, 1
    bne .Lrestore_mark
     sethi %hi(ALT_MARK), %g1
    ld [%g0+FLAGS], %g1
    srl %g1, 0x12, %g1
    andcc %g1, 1, %g0
    bne,a .Lreload_groups
     mov 0x29, %g1
    or %o3, 0x74, %o5
    ld [%g0+0x330], %g1
    st %g1, [%o5]
    ba .Lreload_groups
     mov 0x29, %g1
.Lrestore_mark:
    ld [%g0+VALID], %o5
    or %g1, %lo(ALT_MARK), %g1
    cmp %o5, %g1
    bne .Lreset_done
     nop
    ld [%g0+REQUEST], %g1
    andcc %g1, 2, %g0
    bne .Lreset_done
     mov 0x15, %g1
! Tail-call the lane writer after restoring the group destinations.
.Lreload_groups:
    st %g1, [%g0+0x500]
    call write_groups
     mov 0x5b0, %o0
    call write_lanes
     restore
.Lreset_done:
    nop
    ret
     restore
.size reset_scan_state, .-reset_scan_state

! Program the scan peripherals. Low five bits hold a half-stride,
! while the transfer count multiplies that by the raw row count.
.org 0x1a24
start_panel:
    save %sp, -0x68, %sp
    call drive_line
     mov 0, %o0
    sethi %hi(SCAN), %l5
    ld [%g0+RAW_STRIDE], %o5
    or %l5, 0x40, %o4
    ld [%o4], %l4
    ld [%g0+RAW_ROWS], %g1
    srl %o5, 1, %o5
    smul %o5, %g1, %g1
    and %l4, -0x800, %l4
    or %l4, %g1, %l4
    st %l4, [%o4]
    or %l5, 4, %g1
    ld [%g1], %l4
    and %l4, -0x20, %l4
    sethi %hi(PERIPH), %l6
    or %l4, %o5, %l4
    st %l4, [%g1]
    or %l6, 0x80, %i5
    ld [%i5], %l4
    sethi %hi(GATE), %g1
    and %l4, -0x20, %l4
    or %l4, %o5, %l4
    or %g1, 4, %i3
    or %l6, 0x54, %i4
    ld [%i4], %o4
    ld [%g0+0x298], %g1
    or %l6, 0x70, %o5
    st %g1, [%o5]
    sethi %hi(SYSTEM), %g1
    ld [%g0+0x338], %o5
    or %g1, 0x30, %g1
    st %o5, [%g1]
    ld [%g0+0x32c], %g1
    or %l6, 0x74, %o1
    st %g1, [%o1]
! Set both pairs of buffer limits before enabling transfers.
    sethi %hi(0x5ce0), %o3
    sethi %hi(65535), %g1
    or %o3, 0x290, %l2
    and %o4, 0x1ff, %l7
    or %l5, 0x58, %o0
    or %g1, %lo(65535), %g1
    st %g1, [%o0]
    or %o3, 0xe0, %o3
    or %l5, 0x88, %o4
    st %o3, [%o4]
    sethi %hi(0x80010101), %i2
    or %l5, 0x8c, %o2
    st %l2, [%o2]
    or %i2, 0x101, %l3
    st %l3, [%l6]
    or %l5, 0x5c, %o7
    st %g0, [%o7]
    or %l5, 0x80, %l0
    st %o3, [%l0]
    or %l5, 0x84, %l1
    st %l2, [%l1]
    st %l4, [%i5]
    cmp %l7, 0x114
    bne .Lscan_settings
     st %g0, [%i3]
! Apply the 0x114 override after writing the generic register fields.
    mov 6, %g1
    st %g1, [%i5]
    sethi %hi(0x2414440), %g1
    or %l6, 0x58, %o5
    or %g1, 0x40, %g1
    st %g1, [%o5]
    st %l7, [%i4]
.Lscan_settings:
    ld [%g0+0x3f8], %o5
    or %l6, 8, %g1
    st %o5, [%g1]
    or %l6, 0xc, %o4
    call write_lanes
     st %o5, [%o4]
    or %l6, 0x7c, %o5
    ld [%o5], %l4
    sethi %hi(0xffc00000), %g1
    andn %l4, %g1, %l4
    st %l4, [%o5]
    sethi %hi(AUX), %g1
    ld [%g0+0x340], %o5
    or %g1, 0x64, %g1
    st %o5, [%g1]
    sethi %hi(0x1ffff), %g1
    or %g1, %lo(0x1ffff), %g1
    or %l5, 0x10, %o3
    st %g1, [%o3]
    sethi %hi(0x1fff0000), %o4
    or %l5, 0x30, %o1
    st %o4, [%o1]
    or %l5, 0x14, %o2
    st %o4, [%o2]
    call program_count
     ld [%g0+0x374], %o0
    ld [%g0+0x174], %g1
    cmp %g1, 0
    be .Lfinish_start
     sethi %hi(PORT), %o3
! Split the optional packed setting across two byte-valued registers.
    ldub [%g0+0x174], %g1
    ldub [%g0+0x177], %o5
    or %o3, 8, %o4
    st %g1, [%o4]
    st %o5, [%o3]
.Lfinish_start:
    call reset_scan_state
     mov -1, %o0
    call apply_pairs
     mov 1, %o0
    mov -1, %g1
    st %g1, [%i3]
    st %i2, [%l6]
    ret
     restore
.size start_panel, .-start_panel

! Only enter the service loop while the low tag byte matches %i0.
! An unset tag returns before any peripheral access.
.org 0x1be8
service_tag:
    save %sp, -0x68, %sp
    ld [%g0+SAVED_FLAGS], %g1
    andcc %g1, 0xff, %g0
    be .Lservice_tag_exit
     nop
    ld [%g0+SAVED_FLAGS], %g1
    and %g1, 0xff, %g1
    cmp %g1, %i0
    sethi %hi(0xf0000000), %l0
.Lservice_tag_compare:
    bne .Lservice_tag_ack
     sethi %hi(CONTROL), %g1
    call write_asi2
     nop
    sethi %hi(0x800000), %o5
    sethi %hi(CONTROL), %g1
    andn %l0, %o5, %o5
    or %g1, 0x34, %g1
    st %o5, [%g1]
    sethi %hi(0xff010000), %g1
    or %g1, 0xc, %g1
    sethi %hi(0x2800), %o0
    st %g0, [%g1]
    call delay_ticks
     or %o0, 0x104, %o0
    ld [%g0+SAVED_FLAGS], %g1
    and %g1, 0xff, %g1
    cmp %g1, %i0
    ba .Lservice_tag_compare
     add %l0, 1, %l0
.Lservice_tag_ack:
    or %g1, 0x3c, %g1
    st %g0, [%g1]
.Lservice_tag_exit:
    ret
     restore
.size service_tag, .-service_tag

! Clear and copy exactly one 12 by 9 frame. Last store is in delay slot.
.org 0x1c6c
clear_frame:
    mov 0, %o5
.Lclear:
    sll %o5, 2, %g1
    add %o5, 1, %o5
    cmp %o5, LAST_CELL
    bleu .Lclear
     st %g0, [%o0+%g1]
    retl
     nop
.size clear_frame, .-clear_frame

! Normalize each unsigned halfword independently. Count 1 is a no-op,
! count 4 uses shifts and counts over 8 compensate for halving.
.org 0x1c8c
normalize_frame:
    ld [%g0+RAW_ROWS], %g1
    ld [%g0+RAW_STRIDE], %o5
    smul %g1, %o5, %g1
    srl %g1, 1, %g1
    mov 0, %o3
    cmp %o3, %g1
    bcc .Lnormalize_frame_done
     sethi %hi(65535), %g1
    or %g1, 0x3ff, %o2
    mov 0, %o4
.Lnormalize_frame_pair:
    cmp %o1, 1
    be .Lnormalize_frame_next
     cmp %o1, 4
    bne .Lnormalize_frame_divide
     cmp %o1, 8
    ld [%o4+%o0], %g1
    and %g1, %o2, %o5
    srl %g1, 0x12, %g1
    sll %g1, 0x10, %g1
    ba .Lnormalize_frame_pack
     srl %o5, 2, %o5
.Lnormalize_frame_divide:
    bleu,a .Lnormalize_frame_ordinary
     ld [%o0+%o4], %o5
    ld [%o4+%o0], %o5
    srl %o5, 0x10, %g1
    add %g1, %g1, %g1
    and %o5, %o2, %o5
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %g1, %o1, %g1
    add %o5, %o5, %o5
    sll %g1, 0x10, %g1
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %o5, %o1, %o5
.Lnormalize_frame_pack:
    add %g1, %o5, %g1
    ba .Lnormalize_frame_next
     st %g1, [%o4+%o0]
.Lnormalize_frame_ordinary:
    srl %o5, 0x10, %g1
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %g1, %o1, %g1
    and %o5, %o2, %o5
    sll %g1, 0x10, %g1
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %o5, %o1, %o5
    add %g1, %o5, %g1
    st %g1, [%o0+%o4]
.Lnormalize_frame_next:
    ld [%g0+RAW_ROWS], %g1
    ld [%g0+RAW_STRIDE], %o5
    smul %g1, %o5, %g1
    add %o3, 1, %o3
    srl %g1, 1, %g1
    cmp %o3, %g1
    bcs .Lnormalize_frame_pair
     add %o4, 4, %o4
.Lnormalize_frame_done:
    retl
     nop
.size normalize_frame, .-normalize_frame

.org 0x1d98
copy_frame:
    mov 0, %o4
.Lcopy:
    sll %o4, 2, %o5
    add %o4, 1, %o4
    ld [%o0+%o5], %g1
    cmp %o4, LAST_CELL
    ble .Lcopy
     st %g1, [%o1+%o5]
    retl
     nop
.size copy_frame, .-copy_frame

! Squared separation of coordinates packed as 12 high and 13 low bits.
distance2:
    ld [%o0], %o3
    ld [%o1], %o4
    srl %o3, 16, %o0
    srl %o4, 16, %o2
    and %o0, 4095, %o0
    and %o2, 4095, %o2
    sethi %hi(8191), %g1
    sub %o0, %o2, %o5
    or %g1, %lo(8191), %g1
    and %o4, %g1, %o2
    and %o3, %g1, %o0
    sub %o0, %o2, %o0
    smul %o5, %o5, %o5
    smul %o0, %o0, %o0
    retl
     add %o5, %o0, %o0
.size distance2, .-distance2

! Accept a local maximum, breaking ties by column then row. Skip cells
! outside the one-based electrode rectangle.
.org 0x1dfc
local_peak:
    save %sp, -0x78, %sp
    sll %i1, 3, %g1
    sub %g1, %i1, %g1
    add %g1, %g1, %g1
    add %g1, %i0, %g1
    sethi %hi(GRID), %i5
    or %i5, 0x3a0, %i5
    sll %g1, 2, %g1
    ld [%g1+%i5], %i2
! Two packed signed-byte step tables walk NW, W, SW, N, S, NE, E, SE.
    sethi %hi(0xff000001), %g1
    or %g1, 1, %g1
    st %g1, [%fp-0x18]
    sethi %hi(0x00010000), %g1
    st %g1, [%fp-0x14]
    sethi %hi(0xff0101fe), %g1
    or %g1, 0x1fe, %g1
    st %g1, [%fp-0x10]
    sethi %hi(0x02fe0101), %g1
    or %g1, 0x101, %g1
    st %g1, [%fp-0xc]
    mov %i5, %o7
    mov 0, %i3
    add %fp, -8, %o5
    add %i3, %o5, %i5
.Llocal_peak_neighbor:
    ldsb [%i5-0x10], %g1
    add %i0, %g1, %i0
    ldsb [%i5-8], %g1
    add %i1, %g1, %i1
    add %i1, -1, %g1
    or %i1, %g1, %g1
    cmp %i0, 0
    ble .Llocal_peak_skip
     srl %g1, 0x1f, %i5
    ld [%g0+SENSE], %g1
    cmp %g1, %i0
    addx %g0, 0, %g1
    orcc %g1, %i5, %g0
    bne,a .Llocal_peak_next
     add %i3, 1, %i3
    ld [%g0+DRIVE], %g1
    cmp %i1, %g1
    bgu .Llocal_peak_skip
     sll %i1, 3, %i5
    sub %i5, %i1, %g1
    add %g1, %g1, %g1
    add %g1, %i0, %g1
! An earlier equal sample wins. Later neighbors must strictly exceed us.
    cmp %i3, 3
    bg .Llocal_peak_later
     sll %g1, 2, %i4
    ld [%i4+%o7], %g1
    cmp %g1, %i2
    bl,a .Llocal_peak_next
     add %i3, 1, %i3
    ba .Llocal_peak_done
     mov 0, %i0
.Llocal_peak_later:
    ld [%i4+%o7], %g1
    cmp %g1, %i2
    ble,a .Llocal_peak_next
     add %i3, 1, %i3
    ba .Llocal_peak_done
     mov 0, %i0
.Llocal_peak_skip:
    add %i3, 1, %i3
.Llocal_peak_next:
    cmp %i3, 7
    ble .Llocal_peak_neighbor
     add %i3, %o5, %i5
    mov 1, %i0
.Llocal_peak_done:
    ret
     restore
.size local_peak, .-local_peak

! Clear contact count, special point and ten paired slots.
.org 0x1f0c
clear_points:
    st %g0, [%g0+SPECIAL_POINT]
    st %g0, [%g0+POINT_COUNT]
    mov 0, %o5
.Lclear_points_slot:
    sll %o5, 2, %g1
    add %o5, 1, %o5
    st %g0, [%g1+META]
    cmp %o5, 9
    ble .Lclear_points_slot
     st %g0, [%g1+POINTS]
    retl
     nop
.size clear_points, .-clear_points

! Classify a 3 by 3 neighborhood at one-based column and row.
! Four thresholds are scaled by the argument in %i3, in units of 1/256.
.org 0x1f38
classify_patch:
    save %sp, -0x78, %sp
    add %i0, -1, %g1
    add %i1, -1, %i4
    or %i0, %g1, %g1
    or %i1, %i4, %i5
    orcc %i5, %g1, %g0
    mov %i2, %l3
    bl .Lclassify_patch_none
     mov %i3, %l2
    ld [%g0+SENSE], %g1
    cmp %i0, %g1
    bgu,a .Lclassify_patch_done
     mov 0, %i0
    ld [%g0+DRIVE], %g1
    cmp %i1, %g1
    bgu,a .Lclassify_patch_done
     mov 0, %i0
    add %i0, 1, %o2
    add %i1, 1, %o3
    add %fp, -8, %l1
    add %fp, -0x18, %g1
    mov 3, %i0
.Lclassify_patch_clear_masks:
    st %g0, [%g1]
    addcc %i0, -1, %i0
    bpos .Lclassify_patch_clear_masks
     add %g1, 4, %g1
! Panel flag 2 can seed the last mask with all nine bits set.
    ld [%g0+0x160], %g1
    andcc %g1, 4, %g0
    be .Lclassify_patch_bounds
     mov 4, %i0
    cmp %i1, 1
    be .Lclassify_patch_all_neighbors
     mov 0x1ff, %g1
    ld [%g0+SENSE], %g1
    cmp %i0, %g1
    be .Lclassify_patch_all_neighbors
     mov 0x1ff, %g1
    ld [%g0+DRIVE], %g1
    cmp %i1, %g1
    bne .Lclassify_patch_row_test
     cmp %i4, %o3
    mov 0x1ff, %g1
.Lclassify_patch_all_neighbors:
    st %g1, [%fp-0xc]
.Lclassify_patch_bounds:
    cmp %i4, %o3
.Lclassify_patch_row_test:
    bg .Lclassify_patch_classify
     mov %i4, %i1
    add %i4, %i4, %i5
    add %o3, %o3, %g1
    add %g1, %o3, %g1
    add %i5, %i4, %i5
    sub %i5, %g1, %i5
    sll %i4, 3, %g1
    sub %g1, %i4, %o4
    sethi %hi(GRID), %g1
    or %g1, 0x3a0, %l0
    sub %i5, %o2, %o5
.Lclassify_patch_row:
    add %o2, -2, %i0
    add %o4, %o4, %g1
    add %g1, %i0, %g1
    sll %g1, 2, %g1
    add %i0, %o5, %i5
    add %g1, %l0, %i2
    add %i5, 8, %i3
! Record each threshold crossing at the row-major bit for this sample.
    mov 1, %o0
.Lclassify_patch_column:
    sll %o0, %i3, %o1
    mov 0, %o7
    sll %o7, 2, %i4
.Lclassify_patch_level:
    ld [%i4+LEVELS], %i5
    smul %i5, %l2, %i5
    sra %i5, 0x1f, %g1
    srl %g1, 0x18, %g1
    add %i5, %g1, %i5
    ld [%i2], %g1
    sub %g1, %l3, %g1
    sra %i5, 8, %i5
    add %o7, 1, %o7
    cmp %g1, %i5
    ble .Lclassify_patch_next_level
     add %i4, %l1, %i4
    ld [%i4-0x10], %g1
    or %g1, %o1, %g1
    st %g1, [%i4-0x10]
.Lclassify_patch_next_level:
    cmp %o7, 3
    bleu .Lclassify_patch_level
     sll %o7, 2, %i4
    add %i0, 1, %i0
    add %i3, 1, %i3
    cmp %i0, %o2
    ble .Lclassify_patch_column
     add %i2, 4, %i2
    add %i1, 1, %i1
    add %o5, 3, %o5
    cmp %i1, %o3
    ble .Lclassify_patch_row
     add %o4, 7, %o4
! Bit 4 is the center. Bits 1 and 7 are vertical neighbors,
! bits 3 and 5 are horizontal neighbors.
.Lclassify_patch_classify:
    ld [%fp-0x18], %g1
    andcc %g1, 0x10, %g0
    be .Lclassify_patch_middle
     ld [%fp-0x14], %i5
    ld [%fp-0xc], %g1
    andcc %g1, 0x82, %g0
    be .Lclassify_patch_middle_test
     andcc %i5, 0x10, %g0
    andcc %g1, 0x28, %g0
    bne .Lclassify_patch_done
     mov 3, %i0
    ld [%fp-0x14], %i5
.Lclassify_patch_middle:
    andcc %i5, 0x10, %g0
.Lclassify_patch_middle_test:
    be .Lclassify_patch_low
     ld [%fp-0x10], %g1
    andcc %i5, 0x82, %g0
    be .Lclassify_patch_horizontal
     andcc %i5, 0x28, %g0
    ld [%fp-0xc], %g1
    andcc %g1, 0x28, %g0
    bne,a .Lclassify_patch_done
     mov 2, %i0
    andcc %i5, 0x28, %g0
.Lclassify_patch_horizontal:
    be .Lclassify_patch_low
     ld [%fp-0x10], %g1
    ld [%fp-0xc], %g1
    andcc %g1, 0x82, %g0
    be .Lclassify_patch_low
     ld [%fp-0x10], %g1
    ba .Lclassify_patch_done
     mov 2, %i0
.Lclassify_patch_low:
    andcc %g1, 0x10, %g0
    be .Lclassify_patch_done
     mov 0, %i0
    andcc %g1, 0x82, %g0
    be .Lclassify_patch_done
     andcc %g1, 0x28, %g0
    bne .Lclassify_patch_done
     mov 1, %i0
.Lclassify_patch_none:
    mov 0, %i0
.Lclassify_patch_done:
    ret
     restore
.size classify_patch, .-classify_patch

! Stable compaction of nonempty points and corresponding metadata.
! %o3 is the read cursor and %o2 the write cursor.
.org 0x215c
compact_points:
    mov 0, %o2
    ld [%g0+POINT_COUNT], %g1
    cmp %o2, %g1
    mov 0, %o3
.Ltest:
    bcc .Ldone
     sll %o3, 2, %o5
    ld [%o5+POINTS], %g1
    add %o3, 1, %o3
    cmp %g1, 0
    be .Lnext
     sll %o2, 2, %o4
    st %g1, [%o4+POINTS]
    ld [%o5+META], %g1
    add %o2, 1, %o2
    st %g1, [%o4+META]
.Lnext:
    ld [%g0+POINT_COUNT], %g1
    ba .Ltest
     cmp %o3, %g1
.Ldone:
    retl
     st %o2, [%g0+POINT_COUNT]
.size compact_points, .-compact_points

! Move one signed halfword of ACTIVE toward the selected frame.
! The cursor record contains a sample index, rise shift and fall shift.
.org 0x21ac
follow_sample:
    ld [%o0], %o2
    sethi %hi(ACTIVE), %g1
    add %o2, %o2, %o4
    or %g1, 0x40, %g1
    ldsh [%o4+%g1], %o5
    ld [%g0+FRAME_PTR], %g1
    ldsh [%g1+%o4], %g1
    subcc %g1, %o5, %o3
    be .Lfollow_sample_apply
     sethi %hi(ACTIVE), %g1
    cmp %o3, 0
    ble .Lfollow_sample_fall
     mov 1, %g1
! Nonzero differences always move at least one unit.
    ld [%o0+4], %o5
    sll %g1, %o5, %g1
    cmp %o3, %g1
    bg,a .Lfollow_sample_pack
     sra %o3, %o5, %o3
    ba .Lfollow_sample_pack
     mov 1, %o3
.Lfollow_sample_fall:
    bge .Lfollow_sample_apply
     sethi %hi(ACTIVE), %g1
    ld [%o0+8], %o5
    mov -1, %g1
    sll %g1, %o5, %g1
    cmp %o3, %g1
    bge,a .Lfollow_sample_pack
     mov -1, %o3
    sra %o3, %o5, %o3
.Lfollow_sample_pack:
    sethi %hi(ACTIVE), %g1
.Lfollow_sample_apply:
    or %g1, 0x40, %o1
    add %o2, %o2, %g1
    ldsh [%g1+%o1], %g1
    add %o3, %g1, %o3
! Odd indices select the low half. Preserve the other sample.
    andcc %o2, 1, %g0
    be .Lfollow_sample_high
     sra %o2, 0x1f, %o5
    srl %o5, 0x1f, %o5
    add %o2, %o5, %o5
    sra %o5, 1, %o5
    sll %o5, 2, %o5
    ld [%o5+%o1], %o4
    sethi %hi(0xffff0000), %g1
    and %o4, %g1, %o4
    sethi %hi(65535), %g1
    or %g1, 0x3ff, %g1
    and %o3, %g1, %g1
    add %o4, %g1, %o4
    ba .Lfollow_sample_advance
     st %o4, [%o5+%o1]
.Lfollow_sample_high:
    srl %o5, 0x1f, %o5
    add %o2, %o5, %o5
    sra %o5, 1, %o5
    sll %o5, 2, %o5
    sethi %hi(65535), %g1
    ld [%o5+%o1], %o4
    or %g1, 0x3ff, %g1
    and %o4, %g1, %o4
    sll %o3, 0x10, %g1
    add %g1, %o4, %g1
    st %g1, [%o5+%o1]
.Lfollow_sample_advance:
    ld [%o0], %g1
    ld [%g0+RAW_STRIDE], %o5
    add %g1, %o5, %g1
    retl
     st %g1, [%o0]
.size follow_sample, .-follow_sample

! Drive a configured output. With pulse mode enabled and a positive
! argument, invert the idle level for the configured delay.
.org 0x22b4
drive_line:
    save %sp, -0x68, %sp
    sra %i0, 0x1f, %g1
    ld [%g0+PULSE_TICKS], %o0
    sub %g1, %i0, %g1
    cmp %o0, 0
    be .Lline_done
     srl %g1, 0x1f, %o5
    sethi %hi(SYSTEM), %g1
    or %g1, 0x20, %l0
    ld [%g0+PULSE_ENABLE], %g1
    cmp %g0, %g1
    addx %g0, 0, %g1
    andcc %g1, %o5, %g0
    ld [%g0+IDLE_LEVEL], %g1
    be .Lsteady_line
     xor %i0, %g1, %i0
    cmp %g0, %g1
    subx %g0, -1, %g1
    call delay_ticks
     st %g1, [%l0]
    ld [%g0+IDLE_LEVEL], %g1
    ba .Lline_done
     st %g1, [%l0]
.Lsteady_line:
    sethi %hi(SYSTEM), %g1
    or %g1, 0x20, %g1
    st %i0, [%g1]
.Lline_done:
    ret
     restore
.size drive_line, .-drive_line

! Advance scan startup or run the callback table. Stop at a null entry,
! a request to defer, or the end of the sixty slots.
.org 0x2324
scan_tick:
    save %sp, -0x68, %sp
    call write_asi2
     nop
.Lscan_tick_dispatch:
    ld [%g0+PHASE], %l0
    cmp %l0, 0x28
    bleu .Lscan_tick_startup
     cmp %l0, 0
    st %g0, [%g0+DEFER]
    mov 0, %l1
    sll %l1, 2, %g1
.Lscan_tick_callback:
    ld [%g1+PIPELINE], %g1
    cmp %g1, 0
    be .Lscan_tick_reload
     add %l1, 1, %l1
    call %g1
     nop
    ld [%g0+DEFER], %g1
    cmp %g1, 0
    bne .Lscan_tick_reload
     cmp %l1, 0x3b
    ble,a .Lscan_tick_callback
     sll %l1, 2, %g1
    ba .Lscan_tick_check
     ld [%g0+PHASE], %g1
.Lscan_tick_startup:
    bne .Lscan_tick_calibrate
     cmp %l0, 0x14
    ld [%g0+INIT_FN], %g1
    call %g1
     nop
    call reset_scan_state
     mov 0, %o0
    call apply_pairs
     mov 1, %o0
    ld [%g0+REQUEST], %g1
    and %g1, -5, %g1
    ba .Lscan_tick_reload
     st %g1, [%g0+REQUEST]
.Lscan_tick_calibrate:
    bgu .Lscan_tick_switch
     cmp %l0, 0x15
    andcc %l0, 1, %g0
    bne,a .Lscan_tick_check
     ld [%g0+PHASE], %g1
! Even phases 2..20 run adjustment passes 0..9.
    add %l0, -2, %o0
    call adjust_lanes
     srl %o0, 1, %o0
    call write_lanes
     nop
    ba .Lscan_tick_check
     ld [%g0+PHASE], %g1
.Lscan_tick_switch:
    bgu .Lscan_tick_prepare
     cmp %l0, 0x18
! Phase 21 publishes the first bank word and changes scan settings.
    sethi %hi(CONTROL), %g1
    ld [%g0+SHADOW], %o5
    or %g1, 0x38, %g1
    st %o5, [%g1]
    sethi %hi(PERIPH), %g1
    or %g1, 0x74, %g1
    ld [%g0+0x32c], %o5
    st %o5, [%g1]
    call apply_pairs
     mov 0, %o0
    ld [%g0+REQUEST], %g1
    or %g1, 4, %g1
    st %g1, [%g0+REQUEST]
    ba .Lscan_tick_invoke
     ld [%g0+INIT_FN], %g1
.Lscan_tick_prepare:
    bgu .Lscan_tick_collect
     cmp %l0, 0x28
! Phases 22..24 reset the accumulation buffer.
    mov 0, %o0
    mov 0, %o1
    ld [%g0+ACCUMULATE_FN], %g1
    call %g1
     mov 0, %o2
    sethi %hi(ACTIVE), %o0
    call clear_frame
     or %o0, 0x40, %o0
    ba .Lscan_tick_check
     ld [%g0+PHASE], %g1
.Lscan_tick_collect:
    bgu,a .Lscan_tick_check
     ld [%g0+PHASE], %g1
! Phases 25..40 gather sixteen scans. The ninth sample halves the sum.
    call recent_scan
     sethi %hi(ACTIVE), %l1
    or %l1, 0x40, %o1
    ld [%g0+ACCUMULATE_FN], %g1
    call %g1
     add %l0, -0x18, %o2
    cmp %l0, 0x28
    bne,a .Lscan_tick_check
     ld [%g0+PHASE], %g1
    or %l1, 0x40, %o0
    call normalize_frame
     mov 8, %o1
    ld [%g0+READY_FN], %g1
    cmp %g1, 0
    be,a .Lscan_tick_check
     ld [%g0+PHASE], %g1
.Lscan_tick_invoke:
    call %g1
     nop
.Lscan_tick_reload:
    ld [%g0+PHASE], %g1
! A callback that changed PHASE owns the next tick.
.Lscan_tick_check:
    cmp %l0, %g1
    bne .Lscan_tick_done
     sethi %hi(0x7ffffff0), %g1
    or %g1, 0x3f0, %g1
    cmp %l0, %g1
    bgu,a .Lscan_tick_publish
     sethi %hi(0x10000000), %l0
    add %l0, 1, %l0
.Lscan_tick_publish:
    sethi %hi(CONTROL), %g1
    or %g1, 0x34, %g1
    st %l0, [%g1]
    st %l0, [%g0+PHASE]
.Lscan_tick_done:
    ret
     restore
.size scan_tick, .-scan_tick

! The original two-instruction leaf returns without changing %o0.
.org 0x24e8
empty_callback:
    retl
     nop
.size empty_callback, .-empty_callback

! Center two independent column lists per row. Each list holds at most
! twelve one-based columns. A zero byte ends the list.
.org 0x24f0
center_rows:
    save %sp, -0x98, %sp
    sethi %hi(65535), %o5
    ld [%g0+ROW_RANKS], %g1
    or %o5, 0x3ff, %o5
    and %g1, %o5, %l7
    mov 1, %l3
    ld [%g0+DRIVE], %o5
    cmp %l3, %o5
    bgu .Lcenter_rows_done
     srl %g1, 0x10, %l1
    mov 0xe, %l2
.Lcenter_rows_row:
    mov 0, %l6
    mov 0, %l5
    mov 0, %l4
.Lcenter_rows_list:
    cmp %l1, 0
    be .Lcenter_rows_apply
     mov 0, %l0
    sethi %hi(GRID), %g1
    or %g1, 0x3a0, %o3
    mov 0, %o1
    add %fp, -0x38, %o4
.Lcenter_rows_gather:
    add %l4, %o1, %g1
    ldub [%g1+COLUMN_LISTS], %o5
    add %l2, %o5, %g1
    cmp %o5, 0
    be .Lcenter_rows_sort
     sll %g1, 2, %g1
    ld [%g1+%o3], %g1
    st %g1, [%o4]
    add %o1, 1, %o1
    cmp %o1, 0xb
    ble .Lcenter_rows_gather
     add %o4, 4, %o4
.Lcenter_rows_sort:
    call sort_samples
     add %fp, -0x38, %o0
    cmp %l7, %l1
    bg .Lcenter_rows_average
     mov %l7, %o1
    sll %l7, 2, %g1
    add %g1, %fp, %g1
    add %g1, -0x38, %o5
.Lcenter_rows_sum:
    ld [%o5], %g1
    add %o1, 1, %o1
    add %l0, %g1, %l0
    cmp %o1, %l1
    ble .Lcenter_rows_sum
     add %o5, 4, %o5
! Signed division truncates toward zero. Clamp the mean from below.
.Lcenter_rows_average:
    sub %l1, %l7, %g1
    add %g1, 1, %g1
    sra %l0, 0x1f, %o5
    wr %o5, 0, %y
    nop
    nop
    nop
    sdiv %l0, %g1, %l0
    ldsh [%g0+ROW_FLOOR], %g1
    cmp %l0, %g1
    bl,a .Lcenter_rows_apply
     mov %g1, %l0
.Lcenter_rows_apply:
    sethi %hi(GRID), %g1
    or %g1, 0x3a0, %o2
    mov 0, %o1
.Lcenter_rows_column:
    add %l5, %o1, %g1
    ldub [%g1+COLUMN_LISTS], %o5
    add %l2, %o5, %g1
    sll %g1, 2, %o4
    cmp %o5, 0
    be .Lcenter_rows_advance
     mov %o4, %o3
! Positive means leave negative samples intact and clip small positives.
    cmp %l0, 0
    ble,a .Lcenter_rows_subtract
     ld [%o3+%o2], %g1
    ld [%o4+%o2], %g1
    cmp %g1, %l0
    bge .Lcenter_rows_load
     mov 0, %o4
    cmp %g1, 0
    ble,a .Lcenter_rows_index
     mov %g1, %o4
    ba .Lcenter_rows_gain
     add %l2, %o5, %g1
.Lcenter_rows_load:
    ld [%o3+%o2], %g1
.Lcenter_rows_subtract:
    sub %g1, %l0, %o4
.Lcenter_rows_index:
    add %l2, %o5, %g1
.Lcenter_rows_gain:
    sll %g1, 2, %o5
    ld [%g0+OPTIONS], %g1
    srl %g1, 0x11, %g1
    andcc %g1, 1, %g0
    be .Lcenter_rows_store
     add %o1, 1, %o1
! Gain is an unsigned byte. Arithmetic shift rounds negative products down.
    ldub [%l3+ROW_GAINS], %g1
    smul %o4, %g1, %g1
    sra %g1, 7, %o4
.Lcenter_rows_store:
    cmp %o1, 0xb
    ble .Lcenter_rows_column
     st %o4, [%o5+%o2]
.Lcenter_rows_advance:
    add %l6, 1, %l6
    add %l4, 0xc, %l4
    cmp %l6, 1
    ble .Lcenter_rows_list
     add %l5, 0xc, %l5
    add %l3, 1, %l3
    ld [%g0+DRIVE], %g1
    cmp %l3, %g1
    bleu .Lcenter_rows_row
     add %l2, 0xe, %l2
.Lcenter_rows_done:
    ret
     restore
.size center_rows, .-center_rows

! Add 108 packed words. Halve the running sum exactly at sample nine.
! Mask away the cross-lane bit after each right shift.
.org 0x26a0
accumulate_frame:
    save %sp, -0x68, %sp
    mov %i0, %o7
    cmp %i1, 0
    be .Laccumulate_frame_end
     mov %i2, %i0
    sethi %hi(HALF_LANES), %g1
    or %g1, 0x3ff, %i2
    mov 0, %g1
.Laccumulate_frame_pair:
    sll %g1, 2, %i5
    cmp %i0, 9
    add %g1, 1, %i3
    bne .Laccumulate_frame_weight
     mov %i5, %i4
    ld [%i1+%i5], %g1
    srl %g1, 1, %g1
    and %g1, %i2, %g1
    st %g1, [%i1+%i5]
.Laccumulate_frame_weight:
    cmp %i0, 8
    bleu .Laccumulate_frame_full
     ld [%i1+%i4], %g1
    ld [%o7+%i4], %i5
    srl %i5, 1, %i5
    ba .Laccumulate_frame_sum
     and %i5, %i2, %i5
.Laccumulate_frame_full:
    ld [%o7+%i4], %i5
.Laccumulate_frame_sum:
    add %g1, %i5, %g1
    st %g1, [%i1+%i4]
    cmp %i3, 0x6b
    bleu .Laccumulate_frame_pair
     mov %i3, %g1
.Laccumulate_frame_end:
    ret
     restore
.size accumulate_frame, .-accumulate_frame

! Publish the controller checksum. A mismatch tail-calls drive_line(1).
.org 0x2720
sum_image:
    sethi %hi(SUM_MARK), %g1
    ld [%g0+0x180], %o5
    or %g1, 0x25a, %g1
    cmp %o5, %g1
    mov 0, %o2
    bne .Lsum_image_low
     mov 0, %o3
    sethi %hi(CONTROL), %g1
    or %g1, 0x30, %g1
    ba .Lsum_image_done
     st %o5, [%g1]
! Sum [0, 0x500), then the program starting at 0xd00 up to IMAGE_END
! with a hard upper limit of 0x6800.
.Lsum_image_low:
    ld [%o3], %g1
    add %o3, 4, %o3
    cmp %o3, 0x4ff
    bleu .Lsum_image_low
     add %o2, %g1, %o2
    mov 0xd00, %o3
    ld [%g0+IMAGE_END], %o1
    sethi %hi(0x67ff), %g1
    cmp %o3, %o1
    bcc .Lsum_image_exclude
     or %g1, 0x3ff, %o0
.Lsum_image_program:
    ld [%o3], %o4
    add %o3, 4, %o3
    cmp %o3, %o1
    addx %g0, 0, %o5
    cmp %o0, %o3
    subx %g0, -1, %g1
    andcc %o5, %g1, %g0
    bne .Lsum_image_program
     add %o2, %o4, %o2
! Cancel the two scale words included in the low memory pass.
.Lsum_image_exclude:
    ld [%g0+SCALE], %g1
    sub %o2, %g1, %o2
    ld [%g0+0x200], %g1
    sub %o2, %g1, %o2
    sethi %hi(SUM_MARK), %g1
    or %g1, 0x25a, %g1
    cmp %o2, %g1
    sethi %hi(CONTROL), %g1
    or %g1, 0x30, %g1
    be .Lsum_image_done
     st %o2, [%g1]
    sethi %hi(0x22b4), %g1
    jmp %g1+%lo(0x22b4)
    mov 1, %o0
.Lsum_image_done:
    nop
    retl
     nop
.size sum_image, .-sum_image

! Convert two unsigned halfword frames into a signed difference grid.
! Raw sense lanes are permuted by the panel map. Leave a zero border.
.set RAW_COLS, 0x2fc
.set LANE_MAP, 0x380
.org 0x27e0
subtract_frames:
    save %sp, -104, %sp
    mov %i0, %o7
    sethi %hi(GRID), %g1
    mov %i1, %i0
    or %g1, %lo(GRID), %i5
    mov 0, %i3
.Lempty_grid:
    sll %i3, 2, %g1
    add %i3, 1, %i3
    cmp %i3, 20*14-1
    bleu .Lempty_grid
     st %g0, [%g1+%i5]
    mov 0, %i3
    ld [%g0+RAW_COLS], %g1
    cmp %i3, %g1
    bcc .Lsubtract_done
     sethi %hi(GRID), %g1
    or %g1, %lo(GRID+15*4), %i1
    mov 0, %i2
.Llane:
    ld [%g0+RAW_ROWS], %g1
    cmp %i2, %g1
    bcc .Lmore_lanes
     sll %i3, 2, %g1
    add %g1, %i1, %i4
.Lsubtract:
    ld [%g0+RAW_STRIDE], %g1
    ldub [%i3+LANE_MAP], %i5
    smul %i2, %g1, %g1
    add %g1, %i5, %g1
    add %g1, %g1, %g1
    lduh [%i0+%g1], %i5
    lduh [%o7+%g1], %g1
    sub %g1, %i5, %g1
    st %g1, [%i4]
    add %i2, 1, %i2
    ld [%g0+RAW_ROWS], %g1
    cmp %i2, %g1
    bcs .Lsubtract
     add %i4, 14*4, %i4
.Lmore_lanes:
    add %i3, 1, %i3
    ld [%g0+RAW_COLS], %g1
    cmp %i3, %g1
    bcs .Llane
     mov 0, %i2
.Lsubtract_done:
    ret
     restore
.size subtract_frames, .-subtract_frames

! Compare current, alternate and saved raw frames using dispatch slot 57.
! The scratch result at 0x59c is shared with the weak-cell predicate.
.set VARIATION_FN, 0xfe4
.set VARIATION, 0x59c
.set ALT, 0x61f0
.set SAVED, 0x5b30
choose_frame:
    save %sp, -104, %sp
    sethi %hi(ACTIVE), %l0
    ld [%g0+VARIATION_FN], %g1
    call %g1
     or %l0, %lo(ACTIVE), %o0
    ld [%g0+VARIATION], %g1
    ld [%g0+REQUEST], %o4
    andcc %o4, 2, %g0
    be .Lsave_check
     st %g1, [%g0+0x550]
! Compare against (variation + 432) * 128 / (97 - 6 * history).
    ld [%g0+HISTORY], %o5
    add %o5, %o5, %g1
    add %g1, %o5, %g1
    ld [%g0+VARIATION], %o5
    add %o5, 432, %i1
    add %g1, %g1, %g1
    mov 97, %o5
    sub %o5, %g1, %o5
    sll %i1, 7, %g1
    sra %g1, 31, %o3
    wr %o3, 0, %y
    nop
    nop
    nop
    sdiv %g1, %o5, %i1
    and %o4, -3, %o4
    st %o4, [%g0+REQUEST]
    ld [%g0+VARIATION_FN], %g1
    call %g1
     or %l0, %lo(ALT), %o0
    sethi %hi(SAVED), %o0
    ld [%g0+VARIATION], %l0
    ld [%g0+VARIATION_FN], %g1
    call %g1
     or %o0, %lo(SAVED), %o0
    cmp %i1, %l0
    subx %g0, -1, %o5
    ld [%g0+VARIATION], %g1
    cmp %i1, %g1
    subx %g0, -1, %g1
    orcc %o5, %g1, %g0
    be,a .Lsave_check
     st %g0, [%g0+VALID]
! Apply settings and keep a shadow copy.
    sethi %hi(SETTINGS), %l0
    call write_groups
     or %l0, %lo(SETTINGS), %o0
    or %l0, %lo(SETTINGS), %l0
    mov 0, %i1
.Lshadow:
    sll %i1, 2, %o5
    add %i1, 1, %i1
    ld [%o5+%l0], %g1
    cmp %i1, 23
    ble .Lshadow
     st %g1, [%o5+0x5b0]
    call write_lanes
     nop
    mov 21, %g1
    ba .Lchoose_done
     st %g1, [%g0+0x500]
.Lsave_check:
    ld [%g0+VALID], %g1
    cmp %g1, 0
    bne .Lchoose_done
     sethi %hi(SAVE_MARK), %g1
    or %g1, %lo(SAVE_MARK), %g1
    sethi %hi(ACTIVE), %i0
    sethi %hi(SAVED), %i1
    st %g1, [%g0+VALID]
    st %g0, [%g0+HISTORY+4]
    st %g0, [%g0+HISTORY]
    or %i0, %lo(ACTIVE), %i0
    or %i1, %lo(SAVED), %i1
    call copy_frame
     restore
.Lchoose_done:
    nop
    ret
     restore
.size choose_frame, .-choose_frame

! Detect weak cells. Inputs are one-based column, row, and threshold.
! The vertical baseline uses the minimum. Horizontally use rank two.
.set EDGE_DIV, 0x1d0
.set BASE_GAIN, 0x1d2
.set WINDOW, 0x1d4
.set THRESH_GAIN, 0x1d6
.set WEAK, 0x59c
.set SAMPLE_BUF, 72
.macro row_index row, dest
    sll \row, 3, \dest
    sub \dest, \row, \dest
    add \dest, \dest, \dest
.endm

! Compute 256 * sample - max(0, baseline) * base_gain.
! The subsequent comparison is signed and strict.
.macro compare_rank slot
    ld [%fp-\slot], %g1
    cmp %g1, 0
    bl,a 1f
     st %g0, [%fp-\slot]
1:
    row_index %i1, %g1
    add %g1, %i0, %g1
    sethi %hi(GRID), %o5
    sll %g1, 2, %g1
    or %o5, %lo(GRID), %o5
    ld [%g1+%o5], %o4
    ldsh [%g0+BASE_GAIN], %g1
    ld [%fp-\slot], %o5
    smul %o5, %g1, %o5
    sll %o4, 8, %o4
    ldsh [%g0+THRESH_GAIN], %g1
    sub %o4, %o5, %o4
    smul %g1, %i2, %g1
    cmp %o4, %g1
.endm

.macro take_columns last
    add %fp, -SAMPLE_BUF, %o4
    mov \last, %o2
1:
    ld [%o5], %g1
    st %g1, [%o4]
    add %o5, 4, %o5
    addcc %o2, -1, %o2
    bpos 1b
     add %o4, 4, %o4
.endm

.org 0x29c0
weak_cell:
    save %sp, -168, %sp
    ldsh [%g0+EDGE_DIV], %o5
    cmp %o5, 0
    be .Lvertical
     cmp %i1, 2
    row_index %i1, %g1
    add %g1, %i0, %g1
    sll %g1, 2, %o4
    sethi %hi(GRID), %o3
    or %o3, %lo(GRID), %g1
    ld [%o4+%g1], %g1
    sll %g1, 7, %g1
    sra %g1, 31, %o1
    wr %o1, 0, %y
    nop
    nop
    nop
    sdiv %g1, %o5, %o2
    cmp %i1, 1
    bne,a .Llast_drive
     ld [%g0+DRIVE], %g1
    sethi %hi(GRID+168), %o5
    sll %i0, 2, %g1
    or %o5, %lo(GRID+168), %o5
    ld [%g1+%o5], %g1
    cmp %o2, %g1
    bl .Lset_weak
     mov 1, %g1
    ld [%g0+DRIVE], %g1
.Llast_drive:
    cmp %i1, %g1
    bne .Lvertical
     cmp %i1, 2
    or %o3, %lo(GRID-112), %g1
    ld [%o4+%g1], %g1
    cmp %o2, %g1
    bl .Lweak
     cmp %i1, 2
.Lvertical:
    ble .Lhorizontal
     add %i0, -1, %o5
! Window defaults to three unless configured in the range 4..15.
    lduh [%g0+WINDOW], %o5
    add %o5, -4, %g1
    sll %g1, 16, %g1
    srl %g1, 16, %g1
    cmp %g1, 11
    bgu .Lwindow
     mov 3, %o1
    sll %o5, 16, %g1
    sra %g1, 16, %o1
.Lwindow:
    mov 0, %o2
    cmp %o2, %o1
    bge .Lsort_y
     sethi %hi(GRID), %g1
    or %g1, %lo(GRID-56), %l2
    add %fp, -8, %l0
    or %g1, %lo(GRID), %l1
.Lcollect:
    add %i1, %o2, %o4
    row_index %o4, %g1
    ld [%g0+DRIVE], %o3
    add %g1, %i0, %g1
    sub %o3, %o2, %o5
    sll %g1, 2, %o7
    row_index %o5, %g1
    add %g1, %i0, %g1
    add %o4, -1, %o4
    sll %g1, 2, %o0
    cmp %o4, %o3
    sll %o2, 2, %g1
    add %g1, %l0, %o4
    bleu .Lforward
     add %o2, 1, %o3
    ld [%o0+%l1], %g1
    ba .Lmore
     st %g1, [%o4-64]
.Lforward:
    ld [%o7+%l2], %g1
    st %g1, [%o4-64]
.Lmore:
    cmp %o3, %o1
    bl .Lcollect
     mov %o3, %o2
.Lsort_y:
    call sort_samples
     add %fp, -SAMPLE_BUF, %o0
    compare_rank 72
    bl .Lweak
     add %i0, -1, %o5
! At either edge a sentinel fills the fifth slot.
.Lhorizontal:
    sethi %hi(16384), %g1
    cmp %o5, 1
    bgu .Lcheck_right
     st %g1, [%fp-56]
    sll %i1, 3, %o5
    sub %o5, %i1, %o5
    sethi %hi(GRID), %g1
    sll %o5, 3, %o5
    or %g1, %lo(GRID+4), %g1
    add %o5, %g1, %o5
    take_columns 3
    ba .Lsort_x
     add %fp, -SAMPLE_BUF, %o0
.Lcheck_right:
    ld [%g0+SENSE], %g1
    cmp %i0, %g1
    be .Lright_edge
     add %g1, -1, %g1
    cmp %i0, %g1
    bne .Linterior
     sll %i1, 3, %g1
.Lright_edge:
    sll %i1, 3, %g1
    sub %g1, %i1, %g1
    add %g1, %g1, %o4
    sethi %hi(GRID), %g1
    or %g1, %lo(GRID), %o3
    mov 0, %o2
    add %fp, -SAMPLE_BUF, %o5
.Lbackward:
    ld [%g0+SENSE], %g1
    sub %g1, %o2, %g1
    add %o4, %g1, %g1
    sll %g1, 2, %g1
    ld [%g1+%o3], %g1
    st %g1, [%o5]
    add %o2, 1, %o2
    cmp %o2, 3
    ble .Lbackward
     add %o5, 4, %o5
    ba .Lsort_x
     add %fp, -SAMPLE_BUF, %o0
.Linterior:
    sub %g1, %i1, %g1
    add %g1, %g1, %g1
    add %g1, %i0, %g1
    sethi %hi(GRID), %o5
    sll %g1, 2, %g1
    or %o5, %lo(GRID-8), %o5
    add %g1, %o5, %o5
    take_columns 4
    add %fp, -SAMPLE_BUF, %o0
.Lsort_x:
    call sort_samples
     mov 5, %o1
    compare_rank 68
    bl .Lset_weak
     mov 1, %g1
    st %g0, [%g0+WEAK]
    ba,a .Lreturn_flag
.Lweak:
    mov 1, %g1
.Lset_weak:
    st %g1, [%g0+WEAK]
.Lreturn_flag:
    ret
     restore
.size weak_cell, .-weak_cell

! Sum the absolute change in adjacent signed lane differences between
! successive rows. Each list contains up to twelve one-based lane IDs.
.set SAMPLE_ROWS, 0x17d
.set GROUP_MAP, 0x440
.org 0x2ce0
lane_variation:
    save %sp, -176, %sp
    lduh [%g0+0x548], %g1
    andcc %g1, 1, %g0
    mov %i0, %o2
    mov 0, %o5
    mov 0, %o3
    be .Llist
     mov 0, %o4
    st %g0, [%g0+WEAK]
    ba,a .Lvariation_done
.Llist:
    mov 0, %o7
    add %o4, %o7, %g1
.Lpair:
    ldub [%g1+GROUP_MAP+1], %i3
    cmp %i3, 0
    be .Lnext_list
     ldub [%g1+GROUP_MAP], %i2
    ldub [%g0+SAMPLE_ROWS], %g1
    addcc %g1, -1, %g0
    ldub [%i2+LANE_MAP-1], %i2
    ldub [%i3+LANE_MAP-1], %i3
    bneg .Lnext_pair
     mov 0, %i1
    add %fp, -8, %i0
.Ldifference:
    ld [%g0+RAW_STRIDE], %g1
    smul %g1, %i1, %g1
    add %i3, %g1, %i5
    add %i2, %g1, %g1
    add %g1, %g1, %g1
    ldsh [%o2+%g1], %i4
    add %i5, %i5, %i5
    ldsh [%o2+%i5], %g1
    sub %i4, %g1, %i4
    cmp %i1, 0
    be .Lnext_row
     st %i4, [%i0-72]
    ld [%i0-76], %g1
    subcc %i4, %g1, %g1
    bneg,a .Lnext_row
     sub %o5, %g1, %o5
    add %o5, %g1, %o5
.Lnext_row:
    ldub [%g0+SAMPLE_ROWS], %g1
    add %i1, 1, %i1
    add %g1, -1, %g1
    cmp %i1, %g1
    ble .Ldifference
     add %i0, 4, %i0
.Lnext_pair:
    add %o7, 1, %o7
    cmp %o7, 10
    ble .Lpair
     add %o4, %o7, %g1
.Lnext_list:
    add %o3, 1, %o3
    cmp %o3, 1
    ble .Llist
     add %o4, 12, %o4
    st %o5, [%g0+WEAK]
.Lvariation_done:
    ret
     restore
.size lane_variation, .-lane_variation

! Estimate the background from the sixteen cells on a 5 by 5 perimeter.
! Mirror an out-of-range coordinate pair through the center.
.org 0x2dc4
ring_level:
    save %sp, -0xa8, %sp
    ldub [%g0+RING_HIGH], %g1
    cmp %g1, 0
    bne .Lring_level_enabled
     add %i1, -2, %o0
    st %g0, [%g0+RING_LEVEL]
    ba,a .Lring_level_done
.Lring_level_enabled:
     add %i1, 2, %l6
    cmp %o0, %l6
    bg .Lring_level_sort
     mov 0, %o7
    sll %o0, 3, %g1
    sub %g1, %o0, %l0
    add %i0, 2, %l4
.Lring_level_row:
    add %i0, -2, %o1
    cmp %o1, %l4
    bg .Lring_level_next_row
     add %i1, %i1, %g1
    sub %g1, %o0, %g1
    sll %g1, 3, %o3
    sub %o3, %g1, %o3
    add %l0, %l0, %o5
    add %o5, %o1, %o5
    sra %o0, 0x1f, %o4
    sll %o7, 2, %o2
    sethi %hi(GRID), %g1
    sub %o4, %o0, %o4
    or %g1, 0x3a0, %l7
    sll %o5, 2, %o5
    add %o2, %fp, %o2
    add %o3, %o3, %l3
    srl %o4, 0x1f, %l5
    add %o5, %l7, %o5
    add %o2, -0x48, %o2
    add %i0, -1, %l2
    add %i0, 1, %l1
    add %i1, -1, %o3
! Skip the interior 3 by 3. Compute the opposite cell before bounds checks.
.Lring_level_column:
    add %i0, %i0, %g1
    sub %g1, %o1, %g1
    add %l3, %g1, %g1
    cmp %o1, %l2
    bl .Lring_level_bounds
     sll %g1, 2, %o4
    cmp %o1, %l1
    bg .Lring_level_left
     cmp %o1, 0
    cmp %o0, %o3
    bl .Lring_level_bounds
     add %i1, 1, %g1
    cmp %o0, %g1
    ble,a .Lring_level_next
     add %o1, 1, %o1
.Lring_level_bounds:
    cmp %o1, 0
.Lring_level_left:
    ble,a .Lring_level_append
     ld [%o4+%l7], %g1
    ld [%g0+SENSE], %g1
    cmp %g1, %o1
    subx %g0, -1, %g1
    andcc %g1, %l5, %g0
    be,a .Lring_level_append
     ld [%o4+%l7], %g1
    ld [%g0+DRIVE], %g1
    cmp %o0, %g1
    bgu,a .Lring_level_append
     ld [%o4+%l7], %g1
    ld [%o5], %g1
.Lring_level_append:
    st %g1, [%o2]
    add %o7, 1, %o7
    add %o2, 4, %o2
    add %o1, 1, %o1
.Lring_level_next:
    cmp %o1, %l4
    ble .Lring_level_column
     add %o5, 4, %o5
.Lring_level_next_row:
    add %o0, 1, %o0
    cmp %o0, %l6
    ble .Lring_level_row
     add %l0, 7, %l0
.Lring_level_sort:
    add %fp, -0x48, %o0
    call sort_samples
     mov 0x10, %o1
    ldub [%g0+RING_LOW], %o3
    and %o3, 0xff, %i0
    ldub [%g0+RING_HIGH], %o4
    cmp %i0, %o4
    bg .Lring_level_scale
     mov 0, %o7
    sll %i0, 2, %g1
    add %g1, %fp, %g1
    add %g1, -0x48, %o5
.Lring_level_sum:
    ld [%o5], %g1
    add %i0, 1, %i0
    add %o7, %g1, %o7
    cmp %i0, %o4
    ble .Lring_level_sum
     add %o5, 4, %o5
! Scale the signed sum before dividing by rank count, then truncate toward zero.
.Lring_level_scale:
    and %o3, 0xff, %g1
    ldub [%g0+RING_HIGH], %o5
    sub %o5, %g1, %o5
    ldub [%g0+RING_GAIN], %g1
    add %o5, 1, %o5
    smul %o7, %g1, %g1
    sra %g1, 0x1f, %o4
    wr %o4, 0, %y
    nop
    nop
    nop
    sdiv %g1, %o5, %g1
    sra %g1, 0x1f, %o5
    srl %o5, 0x19, %o5
    add %g1, %o5, %g1
    sra %g1, 7, %g1
    st %g1, [%g0+RING_LEVEL]
.Lring_level_done:
    ret
     restore
.size ring_level, .-ring_level

! Count every invocation and accumulate only pending samples. The first
! active sample starts with a cleared alternate frame.
.org 0x2f8c
sample_frame:
    save %sp, -0x68, %sp
    ld [%g0+FRAME_NUMBER], %g1
    add %g1, 1, %g1
    st %g1, [%g0+FRAME_NUMBER]
    ld [%g0+PENDING], %g1
    cmp %g1, 0
    be .Lsample_frame_done
     sethi %hi(GRID), %o0
    ld [%g0+SAMPLES], %g1
    cmp %g1, 0
    bne .Lsample_frame_append
     or %o0, 0x1f0, %o0
    call clear_frame
     nop
.Lsample_frame_append:
    ld [%g0+PENDING], %o5
    ld [%g0+SAMPLES], %g1
    add %g1, 1, %g1
    add %o5, -1, %o5
    st %g1, [%g0+SAMPLES]
    call recent_scan
     st %o5, [%g0+PENDING]
    sethi %hi(GRID), %o1
    or %o1, 0x1f0, %o1
    ld [%g0+ACCUMULATE_FN], %g1
    call %g1
     ld [%g0+SAMPLES], %o2
.Lsample_frame_done:
    nop
    ret
     restore
.size sample_frame, .-sample_frame

! Select the scan parameter for the final sample. Prefer the normal
! setting unless the active mode or backup counter requests a change.
.org 0x3000
select_scan_parameter:
    ld [%g0+PENDING], %g1
    cmp %g1, 1
    bne .Lselect_scan_parameter_write
     ld [%g0+0x298], %o5
    lduh [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    be,a .Lselect_scan_parameter_fallback
     ld [%g0+0x208], %g1
    ld [%g0+0x170], %g1
    cmp %g1, 0
    be,a .Lselect_scan_parameter_fallback
     ld [%g0+0x208], %g1
    st %g0, [%g0+BACKUP_COUNT]
    ba .Lselect_scan_parameter_write
     mov %g1, %o5
.Lselect_scan_parameter_fallback:
    cmp %g1, 0
    be,a .Lselect_scan_parameter_backup
     ld [%g0+BACKUP_COUNT], %g1
    ld [%g0+0x558], %g1
    cmp %g1, 0
    bne,a .Lselect_scan_parameter_backup
     ld [%g0+BACKUP_COUNT], %g1
    st %g0, [%g0+BACKUP_COUNT]
    ba .Lselect_scan_parameter_write
     ld [%g0+0x234], %o5
.Lselect_scan_parameter_backup:
    cmp %g1, 0
    be,a .Lselect_scan_parameter_write
     ld [%g0+0x33c], %o5
.Lselect_scan_parameter_write:
    sethi %hi(PERIPH), %g1
    or %g1, 0x70, %g1
    retl
     st %o5, [%g1]
.size select_scan_parameter, .-select_scan_parameter

! Pick an accumulated frame, wait for the backup window, or defer.
! Normalizing must precede the remapping and subtraction callback.
.org 0x3080
publish_frame:
    save %sp, -0x68, %sp
    ld [%g0+PENDING], %g1
    cmp %g1, 0
    be .Lpublish_frame_current
     sethi %hi(GRID), %o0
    ld [%g0+FLAGS], %o4
    srl %o4, 0x10, %g1
    andcc %g1, 1, %g0
    be,a .Lpublish_frame_backup
     ld [%g0+BACKUP_DELAY], %g1
    ld [%g0+0x558], %g1
    cmp %g1, 0
    bne,a .Lpublish_frame_backup
     ld [%g0+BACKUP_DELAY], %g1
    ld [%g0+SAMPLES], %g1
    cmp %g1, 1
    bne,a .Lpublish_frame_backup
     ld [%g0+BACKUP_DELAY], %g1
    sethi %hi(GRID), %o0
.Lpublish_frame_current:
    or %o0, 0x1f0, %o0
    st %o0, [%g0+FRAME_PTR]
    st %g0, [%g0+PENDING]
    ba .Lpublish_frame_publish
     ld [%g0+SAMPLES], %o1
.Lpublish_frame_backup:
    cmp %g1, 0
    bne .Lpublish_frame_defer
     mov 1, %g1
    ld [%g0+PERIOD], %o5
    ld [%g0+BACKUP_COUNT], %g1
    cmp %g1, %o5
    bcc .Lpublish_frame_available
     sethi %hi(SAVED), %g1
    mov 1, %g1
    st %o5, [%g0+BACKUP_DELAY]
    st %g1, [%g0+DEFER]
    ba .Lpublish_frame_done
     st %g0, [%g0+BACKUP_COUNT]
.Lpublish_frame_available:
    andcc %o4, 0x400, %g0
    bne .Lpublish_frame_selected
     or %g1, 0x330, %g1
    sethi %hi(SAVED), %g1
    or %g1, 0x180, %g1
.Lpublish_frame_selected:
    st %g1, [%g0+FRAME_PTR]
    ld [%g0+BACKUP_COUNT], %o1
    ba .Lpublish_frame_publish
     ld [%g0+FRAME_PTR], %o0
.Lpublish_frame_defer:
    ba .Lpublish_frame_done
     st %g1, [%g0+DEFER]
.Lpublish_frame_publish:
    call normalize_frame
     nop
    sethi %hi(GRID), %o1
    ld [%g0+SUBTRACT_FN], %g1
    or %o1, 0x40, %o1
    call %g1
     ld [%g0+FRAME_PTR], %o0
! Invalidate the old tracking state after a frame change.
    ld [%g0+TRACK_STATE], %g1
    and %g1, -0x201, %g1
    st %g1, [%g0+TRACK_STATE]
    mov 0x80, %g1
    st %g1, [%g0+0x56c]
    ld [%g0+0x200], %g1
    cmp %g1, 0
    bne,a .Lpublish_frame_set
     ld [%g0+FLAGS], %g1
    ld [%g0+FLAGS], %o5
    srl %o5, 0x10, %g1
    andcc %g1, 1, %g0
    be,a .Lpublish_frame_clear
     sethi %hi(0x1000), %g1
    ld [%g0+FLAGS], %g1
.Lpublish_frame_set:
    sethi %hi(0x1000), %o5
    ba .Lpublish_frame_finish
     or %g1, %o5, %g1
.Lpublish_frame_clear:
    andn %o5, %g1, %g1
.Lpublish_frame_finish:
    st %g1, [%g0+FLAGS]
    ld [%g0+FLAGS], %g1
    and %g1, -0x41, %g1
    st %g1, [%g0+FLAGS]
.Lpublish_frame_done:
    ret
     restore
.size publish_frame, .-publish_frame

! Merge saved request bits and optionally copy the tagged high half.
! Tail jump directly to the tag service with the original return address.
.org 0x31c0
consume_flags:
    ld [%g0+SAVED_FLAGS], %o5
    sethi %hi(0xff000000), %g1
    and %o5, %g1, %o3
    andcc %o5, -0x100, %g0
    be .Lconsume_flags_service
     mov 0xa5, %o0
    sethi %hi(65535), %o2
    or %o2, 0x300, %g1
    and %o5, %g1, %o4
    sethi %hi(0xa5000000), %g1
    cmp %o3, %g1
    be .Lconsume_flags_service
     nop
    ld [%g0+REQUEST], %g1
    or %g1, %o4, %g1
    st %g1, [%g0+REQUEST]
    ld [%g0+0x500], %g1
    cmp %g1, 0x28
    st %g0, [%g0+SAVED_FLAGS]
    bleu .Lconsume_flags_service
     sethi %hi(0xffff0000), %g1
    and %o5, %g1, %o5
    sethi %hi(0x5a000000), %g1
    cmp %o3, %g1
    bne .Lconsume_flags_service
     or %o2, 0x3ff, %o4
    ld [%g0+FLAGS], %g1
    and %g1, %o4, %g1
    or %g1, %o5, %g1
    st %g1, [%g0+FLAGS]
.Lconsume_flags_service:
    sethi %hi(0x1be8), %g1
    jmp %g1+%lo(0x1be8)
    nop
    nop
.size consume_flags, .-consume_flags

! Scale packed samples by the count. At counts above eight, reduce
! each lane by one bit before multiplying the full word.
.org 0x3248
scale_frame:
    ld [%g0+RAW_STRIDE], %o5
    ld [%g0+RAW_ROWS], %g1
    smul %g1, %o5, %g1
    srl %g1, 1, %g1
    mov 0, %o5
    cmp %o5, %g1
    bcc .Lscale_frame_done
     sethi %hi(HALF_LANES), %g1
    or %g1, 0x3ff, %o3
.Lscale_frame_pair:
    add %o5, 1, %o4
    cmp %o1, 8
    ble .Lscale_frame_full
     sll %o5, 2, %o5
    ld [%o0+%o5], %g1
    srl %g1, 1, %g1
    ba .Lscale_frame_scale
     and %g1, %o3, %g1
.Lscale_frame_full:
    ld [%o0+%o5], %g1
.Lscale_frame_scale:
    smul %g1, %o1, %g1
    st %g1, [%o0+%o5]
    ld [%g0+RAW_STRIDE], %o5
    ld [%g0+RAW_ROWS], %g1
    smul %g1, %o5, %g1
    srl %g1, 1, %g1
    cmp %o4, %g1
    bcs .Lscale_frame_pair
     mov %o4, %o5
.Lscale_frame_done:
    retl
     nop
.size scale_frame, .-scale_frame

! Find the largest vertical peak count in any column. Select the first
! exceeded count threshold, rescale the gain and optionally collect more scans.
.org 0x32bc
peak_resample:
    save %sp, -0x68, %sp
    lduh [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    bne .Lpeak_resample_done
     nop
    ld [%g0+PEAK_MIN], %l3
    cmp %l3, 0
    be .Lpeak_resample_done
     nop
    ld [%g0+PENDING], %g1
    ld [%g0+SAMPLES], %o5
    add %g1, %o5, %o4
    ld [%g0+PERIOD], %g1
    cmp %o4, %g1
    bne .Lpeak_resample_done
     nop
    ld [%g0+BACKUP_COUNT], %o5
    ld [%g0+BACKUP_DELAY], %g1
    add %g1, %o5, %g1
    cmp %g1, %o4
    be .Lpeak_resample_measure
     cmp %o5, 0
    bne .Lpeak_resample_done
     nop
.Lpeak_resample_measure:
    ldub [%g0+COL_COUNT], %l1
    andcc %l1, 0xff, %g0
    mov 0, %o7
    be .Lpeak_resample_select
     mov 1, %o3
    ldub [%g0+LAST_ROW], %l2
    sethi %hi(GRID), %o1
    mov 1, %o2
.Lpeak_resample_column:
    cmp %o2, %l2
    bg .Lpeak_resample_maximum
     mov 0, %l0
    sll %o3, 2, %g1
    add %g1, 0x38, %o4
    or %o1, 0x3a0, %l6
    or %o1, 0x368, %l5
    or %o1, 0x3d8, %l4
    ldub [%g0+LAST_ROW], %o0
! Accept a plateau only at its first row. The top and bottom have one neighbor.
.Lpeak_resample_row:
    ld [%o4+%l6], %o5
    cmp %o5, %l3
    bl,a .Lpeak_resample_next_row
     add %o2, 1, %o2
    cmp %o2, 1
    be,a .Lpeak_resample_below
     ldub [%g0+LAST_ROW], %g1
    ld [%o4+%l5], %g1
    cmp %o5, %g1
    ble,a .Lpeak_resample_next_row
     add %o2, 1, %o2
    ldub [%g0+LAST_ROW], %g1
.Lpeak_resample_below:
    cmp %o2, %g1
    be,a .Lpeak_resample_advance
     add %l0, 1, %l0
    ld [%o4+%l4], %g1
    cmp %o5, %g1
    bl,a .Lpeak_resample_next_row
     add %o2, 1, %o2
    add %l0, 1, %l0
.Lpeak_resample_advance:
    add %o2, 1, %o2
.Lpeak_resample_next_row:
    cmp %o2, %o0
    ble .Lpeak_resample_row
     add %o4, 0x38, %o4
.Lpeak_resample_maximum:
    cmp %l0, %o7
    bg,a .Lpeak_resample_next_column
     mov %l0, %o7
.Lpeak_resample_next_column:
    add %o3, 1, %o3
    and %l1, 0xff, %g1
    cmp %o3, %g1
    ble,a .Lpeak_resample_column
     mov 1, %o2
.Lpeak_resample_select:
    mov 0, %o3
    ldub [%o3+PEAK_COUNTS], %g1
.Lpeak_resample_level:
    cmp %g1, 0
    be,a .Lpeak_resample_next_level
     add %o3, 1, %o3
    cmp %o7, %g1
    bg,a .Lpeak_resample_apply
     ldub [%o3+PEAK_GAINS], %g1
    add %o3, 1, %o3
.Lpeak_resample_next_level:
    cmp %o3, 3
    ble,a .Lpeak_resample_level
     ldub [%o3+PEAK_COUNTS], %g1
    ba,a .Lpeak_resample_done
.Lpeak_resample_apply:
     ld [%g0+0x56c], %o5
    smul %g1, %o5, %g1
    srl %g1, 7, %g1
    st %g1, [%g0+0x56c]
    ldub [%o3+EXTRA_SCANS], %l0
    cmp %l0, 0
    be .Lpeak_resample_done
     mov 1, %g1
! Undo normalization before appending samples.
    st %g1, [%g0+DEFER]
    ld [%g0+FRAME_PTR], %o0
    call scale_frame
     ld [%g0+PERIOD], %o1
    ld [%g0+PENDING], %g1
    add %g1, %l0, %g1
    st %g1, [%g0+PENDING]
    ld [%g0+BACKUP_DELAY], %o5
    ld [%g0+PERIOD], %g1
    cmp %o5, %g1
    bgu .Lpeak_resample_done
     add %o5, %l0, %g1
    st %g1, [%g0+BACKUP_DELAY]
.Lpeak_resample_done:
    ret
     restore
.size peak_resample, .-peak_resample

! Check packed sample limits and lane shadows on a periodic timer.
! Report excess counts to CONTROL+0x3c.
.org 0x3470
range_watch:
    save %sp, -0x68, %sp
    ld [%g0+PENDING], %g1
    cmp %g1, 0
    bne .Lrange_watch_done
     nop
    ld [%g0+RANGE_TICKS], %g1
    add %g1, 1, %g1
    ld [%g0+CHECK_INTERVAL], %o5
    cmp %g1, %o5
    bcs .Lrange_watch_done
     st %g1, [%g0+RANGE_TICKS]
    ld [%g0+SAMPLE_LIMIT], %o4
    cmp %o4, 0
    be .Lrange_watch_lanes
     st %g0, [%g0+RANGE_TICKS]
    ld [%g0+RAW_ROWS], %o5
    ld [%g0+RAW_STRIDE], %g1
    smul %o5, %g1, %o3
    sethi %hi(8191), %g1
! Two 13-bit bounds occupy bits 0..25. The upper six bits give the count limit.
    or %g1, 0x3ff, %g1
    srl %o4, 0xd, %o5
    mov 0, %l1
    and %o5, %g1, %o1
    cmp %l1, %o3
    and %o4, %g1, %o0
    mov 0, %o2
    bcc .Lrange_watch_compare
     mov 0, %l0
    sethi %hi(ACTIVE), %g1
    or %g1, 0x40, %l2
    or %g1, 0x1f0, %o7
    add %l0, %l0, %o5
! Alternate samples have only an upper bound. Active samples use both.
.Lrange_watch_sample:
    lduh [%o5+%o7], %g1
    cmp %o1, %g1
    addx %g0, %l1, %l1
    ldsh [%o5+%l2], %g1
    cmp %g1, %o0
    bcs .Lrange_watch_outside
     add %l0, 1, %l0
    cmp %g1, %o1
    bleu .Lrange_watch_next
     cmp %l0, %o3
.Lrange_watch_outside:
    add %o2, 1, %o2
    cmp %l0, %o3
.Lrange_watch_next:
    bcs .Lrange_watch_sample
     add %l0, %l0, %o5
.Lrange_watch_compare:
    srl %o4, 0x1a, %l0
    cmp %l1, %l0
    bg .Lrange_watch_active
     mov 1, %o5
    mov 0, %o5
.Lrange_watch_active:
    cmp %o2, %l0
    bg .Lrange_watch_either
     mov 1, %g1
    mov 0, %g1
.Lrange_watch_either:
    orcc %o5, %g1, %g0
    be,a .Lrange_watch_enabled
     ld [%g0+LANE_LIMIT], %g1
    sethi %hi(CONTROL), %g1
    sethi %hi(0x2000000), %o5
    or %g1, 0x3c, %g1
    st %o5, [%g1]
.Lrange_watch_lanes:
    ld [%g0+LANE_LIMIT], %g1
.Lrange_watch_enabled:
    cmp %g1, 0
    be .Lrange_watch_done
     mov 0, %l1
    ld [%g0+BANKS], %g1
    cmp %l1, %g1
    mov 0, %l2
.Lrange_watch_bank:
    bcc .Lrange_watch_limit
     mov 0, %l0
.Lrange_watch_lane:
    ld [%g0+RAW_STRIDE], %g1
    cmp %l0, %g1
    bcc,a .Lrange_watch_next_bank
     add %l2, 1, %l2
    call map_lane
     mov %l0, %o0
    mov %o0, %o1
    call read_lane
     mov %l2, %o0
    sethi %hi(65535), %g1
    ld [%g0+LANE_LIMIT], %o5
    or %g1, 0x3ff, %g1
    and %o5, %g1, %o5
    cmp %o0, %o5
    addx %g0, %l1, %l1
    ba .Lrange_watch_lane
     add %l0, 1, %l0
.Lrange_watch_next_bank:
    ld [%g0+BANKS], %g1
    ba .Lrange_watch_bank
     cmp %l2, %g1
.Lrange_watch_limit:
    lduh [%g0+LANE_LIMIT], %g1
    cmp %l1, %g1
    bleu .Lrange_watch_done
     sethi %hi(CONTROL), %g1
    sethi %hi(0x1000000), %o5
    or %g1, 0x3c, %g1
    st %o5, [%g1]
.Lrange_watch_done:
    ret
     restore
.size range_watch, .-range_watch

! Check ranked column means against the bank tolerance. Request service
! after three consecutive failing inspections.
.org 0x3600
drift_watch:
    save %sp, -0x68, %sp
    lduh [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    bne .Ldrift_watch_done
     nop
    ld [%g0+CHECK_INTERVAL], %o5
    cmp %o5, 0
    be .Ldrift_watch_done
     nop
    ld [%g0+REQUEST], %g1
    andcc %g1, 0x100, %g0
    bne .Ldrift_watch_done
     nop
    ld [%g0+DRIFT_TICKS], %g1
    add %g1, 1, %g1
    cmp %g1, %o5
    bcs .Ldrift_watch_done
     st %g1, [%g0+DRIFT_TICKS]
    mov 0, %l2
    ld [%g0+BANKS], %g1
    cmp %l2, %g1
    st %g0, [%g0+DRIFT_TICKS]
    mov 0, %l1
.Ldrift_watch_bank:
    bcc .Ldrift_watch_streak
     sll %l1, 2, %l3
    ld [%l3+TOLERANCES], %g1
    cmp %g1, 0
    be .Ldrift_watch_next_bank
     mov 0, %l0
.Ldrift_watch_column:
    ldub [%g0+COL_COUNT], %g1
.Ldrift_watch_check:
    cmp %l0, %g1
    bge .Ldrift_watch_next_bank
     sethi %hi(ACTIVE), %o2
    ld [%g0+FLAGS], %g1
    andcc %g1, 0x20, %g0
    ldub [%l0+COLUMN_MAP], %g1
    or %o2, 0x1f0, %o2
    mov %l1, %o0
    bne .Ldrift_watch_measure
     and %g1, 0xff, %o1
    sethi %hi(ACTIVE), %o2
    and %g1, 0xff, %o1
    or %o2, 0x40, %o2
    mov %l1, %o0
.Ldrift_watch_measure:
    call rank_mean
     add %l0, 1, %l0
    ld [%l3+TOLERANCES], %g1
    ld [%g0+TARGET_LEVEL], %o5
    add %o0, %g1, %o4
    add %o5, %g1, %g1
    cmp %o0, %g1
    bgu,a .Ldrift_watch_column
     add %l2, 1, %l2
    cmp %o4, %o5
    bcc,a .Ldrift_watch_check
     ldub [%g0+COL_COUNT], %g1
    ba .Ldrift_watch_column
     add %l2, 1, %l2
.Ldrift_watch_next_bank:
    add %l1, 1, %l1
    ld [%g0+BANKS], %g1
    ba .Ldrift_watch_bank
     cmp %l1, %g1
.Ldrift_watch_streak:
    ld [%g0+DRIFT_STREAK], %o4
    orcc %o4, %l2, %g0
    bne .Ldrift_watch_update
     cmp %l2, 0
! Alternate the frame only on a clean check following a clean check.
    ld [%g0+FLAGS], %o5
    srl %o5, 5, %g1
    and %g1, 1, %g1
    xor %g1, 1, %g1
    sll %g1, 5, %g1
    and %o5, -0x21, %o5
    or %o5, %g1, %o5
    st %o5, [%g0+FLAGS]
.Ldrift_watch_update:
    bne .Ldrift_watch_fail
     add %o4, 1, %g1
    ba .Ldrift_watch_limit
     st %g0, [%g0+DRIFT_STREAK]
.Ldrift_watch_fail:
    st %g1, [%g0+DRIFT_STREAK]
.Ldrift_watch_limit:
    ld [%g0+DRIFT_STREAK], %g1
    cmp %g1, 2
    ble .Ldrift_watch_done
     sethi %hi(0x10000), %o5
    ld [%g0+REQUEST], %g1
    or %g1, %o5, %g1
    st %g1, [%g0+REQUEST]
.Ldrift_watch_done:
    ret
     restore
.size drift_watch, .-drift_watch

! Remember up to sixteen cells below the selected signed threshold.
! Each record packs column, row and a saturating 16-bit observation count.
.org 0x3760
track_low_cells:
    save %sp, -0xa8, %sp
    ld [%g0+FLAGS], %g1
    srl %g1, 0xc, %g1
    andcc %g1, 1, %g0
    bne .Ltrack_low_cells_done
     nop
    ld [%g0+PHASE], %i5
    ld [%g0+0x1f4], %g1
    cmp %i5, %g1
    bgu .Ltrack_low_cells_done
     nop
    ld [%g0+REQUEST], %g1
    srl %g1, 0xb, %g1
    and %g1, 1, %g1
    cmp %g0, %g1
    subx %g0, -1, %o5
    add %o5, %o5, %o2
    ldsh [%o2+LOW_THRESHOLDS], %g1
    cmp %g1, 0
    be .Ltrack_low_cells_done
     add %fp, -0x48, %g1
    mov 0xf, %i4
.Ltrack_low_cells_clear_seen:
    st %g0, [%g1]
    addcc %i4, -1, %i4
    bpos .Ltrack_low_cells_clear_seen
     add %g1, 4, %g1
    mov 1, %i0
    ld [%g0+DRIVE], %g1
    cmp %i0, %g1
    bgu .Ltrack_low_cells_expire
     sethi %hi(GRID), %g1
    or %g1, 0x3a0, %o1
    mov 7, %o3
.Ltrack_low_cells_row:
    mov 1, %i2
    ld [%g0+SENSE], %g1
    cmp %i2, %g1
    bgu .Ltrack_low_cells_next_row
     sll %o3, 3, %g1
    add %g1, %o1, %g1
    add %g1, 4, %i1
.Ltrack_low_cells_column:
    ldsh [%o2+LOW_THRESHOLDS], %i5
    ld [%i1], %g1
    cmp %g1, %i5
    bge,a .Ltrack_low_cells_check_column
     add %i2, 1, %i2
    sll %i2, 0x18, %g1
    sll %i0, 0x10, %i5
    add %g1, %i5, %g1
    add %g1, 1, %o7
    mov 0, %i4
    mov 1, %o4
    add %fp, -0x48, %i3
.Ltrack_low_cells_slot:
    sll %i4, 2, %i5
    ldub [%i5+LOW_CELLS], %g1
    cmp %i2, %g1
    bne .Ltrack_low_cells_occupied
     add %i4, 1, %i4
    ldub [%i5+LOW_ROW], %g1
    cmp %i0, %g1
    bne,a .Ltrack_low_cells_available
     lduh [%i5+LOW_CELLS], %g1
    st %o4, [%i3]
! Stop incrementing at 511 while retaining the seen flag.
    lduh [%i5+LOW_AGE], %g1
    cmp %g1, 0x1fe
    bgu,a .Ltrack_low_cells_check_column
     add %i2, 1, %i2
    ld [%i5+LOW_CELLS], %g1
    add %g1, 1, %g1
    ba .Ltrack_low_cells_next_column
     st %g1, [%i5+LOW_CELLS]
.Ltrack_low_cells_occupied:
    lduh [%i5+LOW_CELLS], %g1
.Ltrack_low_cells_available:
    cmp %g1, 0
    bne .Ltrack_low_cells_next_slot
     cmp %i4, 0xf
    st %o4, [%i3]
    ba .Ltrack_low_cells_next_column
     st %o7, [%i5+LOW_CELLS]
.Ltrack_low_cells_next_slot:
    bleu .Ltrack_low_cells_slot
     add %i3, 4, %i3
.Ltrack_low_cells_next_column:
    add %i2, 1, %i2
.Ltrack_low_cells_check_column:
    ld [%g0+SENSE], %g1
    cmp %i2, %g1
    bleu .Ltrack_low_cells_column
     add %i1, 4, %i1
.Ltrack_low_cells_next_row:
    add %i0, 1, %i0
    ld [%g0+DRIVE], %g1
    cmp %i0, %g1
    bleu .Ltrack_low_cells_row
     add %o3, 7, %o3
! Clear stale records and count surviving cells at or above the minimum age.
.Ltrack_low_cells_expire:
    mov 0, %i2
    mov 0, %i4
    add %fp, -8, %i3
    sll %i4, 2, %i5
.Ltrack_low_cells_sweep:
    add %i5, %i3, %g1
    ld [%g1-0x40], %g1
    cmp %g1, 0
    bne,a .Ltrack_low_cells_count
     lduh [%i5+LOW_AGE], %i5
    ba .Ltrack_low_cells_next
     st %g0, [%i5+LOW_CELLS]
.Ltrack_low_cells_count:
    ldub [%o5+MIN_AGES], %g1
    cmp %i5, %g1
    subx %i2, -1, %i2
.Ltrack_low_cells_next:
    add %i4, 1, %i4
    cmp %i4, 0xf
    bleu .Ltrack_low_cells_sweep
     sll %i4, 2, %i5
    ldub [%o5+LOW_LIMITS], %g1
    cmp %i2, %g1
    bleu .Ltrack_low_cells_done
     sethi %hi(0x80000), %i5
    ld [%g0+REQUEST], %g1
    or %g1, %i5, %g1
    st %g1, [%g0+REQUEST]
.Ltrack_low_cells_done:
    ret
     restore
.size track_low_cells, .-track_low_cells
! Compare two groups of up to twelve columns over the selected rows.
! %o5 accumulates threshold excess. The final row supplies the two
! minima used for weighting. Output bit 2 follows a debounced comparison
! against bit 3. The physical meaning of this peripheral line is unknown.
.set ROWS, 0x200
.set END_ROW, 0x238
.set FLOOR, 0x23a
.set LIMIT, 0x23c
.set TRIP, 0x23e
.set HOLDOFF, 0x290
.set COLUMNS, 0x440
.set SCORE, 0x504
.set STREAK, 0x6d8
.set OUTPUT, 0xff06002c

! Signed 32-bit division with sign extension through the Y register.
.macro divide_score
    sra %i5, 31, %o5
    wr %o5, 0, %y
    nop
    nop
    nop
    sdiv %i5, %g1, %i5
.endm

.org 0x3930
group_score:
    save %sp, -112, %sp
    ld [%g0+ROWS], %g1
    cmp %g1, 0
    bne,a .Lenabled
     lduh [%g0+LIMIT], %g1
    ld [%g0+FLAGS], %g1
    and %g1, -5, %g1
    st %g1, [%g0+FLAGS]
    sethi %hi(OUTPUT), %g1
    or %g1, %lo(OUTPUT), %g1
    st %g0, [%g1]
    ba .Lscore_end
     st %g0, [%g0+STREAK]
.Lenabled:
    mov %g1, %i2
    cmp %g1, 10
    mov 0, %o5
    bgu .Lstart
     mov %g1, %o1
    mov 1, %i2
.Lstart:
    sll %i2, 3, %g1
    sub %g1, %i2, %g1
    add %g1, %g1, %i5
    ba .Lcheck_row
     lduh [%g0+END_ROW], %o3
.Lgroups:
    or %g1, %lo(GRID), %o0
    mov 0, %o4
    add %fp, -8, %i1
    mov 0, %o7
    sethi %hi(4096), %o2
.Lgroup:
    st %o2, [%i1-8]
    mov 0, %i0
    add %o7, %i0, %g1
.Lsample:
    ldub [%g1+COLUMNS], %i4
    add %i5, %i4, %g1
    cmp %i4, 0
    be .Lreduce
     sll %g1, 2, %g1
    ld [%g1+%o0], %i4
    ld [%i1-8], %g1
    cmp %i4, %g1
    bge .Lexcess
     add %i0, 1, %i0
    st %i4, [%i1-8]
.Lexcess:
    lduh [%g0+FLOOR], %g1
    cmp %i4, %g1
    ble .Lnext_sample
     sub %i4, %g1, %i3
    add %o5, %i3, %o5
.Lnext_sample:
    cmp %i0, 11
    bleu,a .Lsample
     add %o7, %i0, %g1
.Lreduce:
    cmp %i0, 0
    be,a .Ladvance
     add %o4, 1, %o4
    lduh [%g0+FLOOR], %i4
    ld [%i1-8], %g1
    cmp %g1, %i4
    bl,a .Lcount_group
     st %i4, [%i1-8]
    smul %g1, %i0, %g1
    sub %o5, %g1, %o5
.Lcount_group:
    add %o4, 1, %o4
.Ladvance:
    add %o7, 12, %o7
    cmp %o4, 1
    bleu .Lgroup
     add %i1, 4, %i1
    add %i2, 1, %i2
    add %i5, 14, %i5
.Lcheck_row:
    cmp %o3, 0
    bne,a .Lbound
     cmp %i2, %o3
    ld [%g0+ROWS], %g1
    cmp %i2, %g1
.Lbound:
    bgu .Lweight
     cmp %i2, 18
    bleu .Lgroups
     sethi %hi(GRID), %g1
.Lweight:
    cmp %o5, 0
    ble .Lzero
     ld [%fp-16], %g1
    smul %o5, %g1, %i5
    ld [%fp-12], %i4
    add %i4, %g1, %g1
    sll %i5, 2, %i5
    divide_score
    smul %i5, %i4, %i5
    divide_score
    ba .Lclassify
     st %i5, [%g0+SCORE]
.Lzero:
    st %g0, [%g0+SCORE]
.Lclassify:
    lduh [%g0+TRIP], %i5
    ld [%g0+SCORE], %g1
    cmp %g1, %i5
    bg,a .Lhigh
     ld [%g0+FLAGS], %g1
    sll %o1, 16, %g1
    srl %g1, 16, %i5
    cmp %i5, 0
    be,a .Llow
     ld [%g0+FLAGS], %g1
    ldub [%g0+POINT_COUNT+3], %g1
    cmp %g1, %i5
    bcs .Llow
     ld [%g0+FLAGS], %g1
.Lhigh:
    andcc %g1, 8, %g0
    be,a .Lincrement
     ld [%g0+STREAK], %g1
    ba .Ldebounce
     st %g0, [%g0+STREAK]
.Llow:
    andcc %g1, 8, %g0
    be,a .Ldebounce
     st %g0, [%g0+STREAK]
    ld [%g0+STREAK], %g1
.Lincrement:
    add %g1, 1, %g1
    st %g1, [%g0+STREAK]
.Ldebounce:
    ld [%g0+STREAK], %i5
    ld [%g0+HOLDOFF], %g1
    cmp %i5, %g1
    bleu .Lpublish
     ld [%g0+FLAGS], %i5
    srl %i5, 3, %g1
    and %g1, 1, %g1
    xor %g1, 1, %g1
    sll %g1, 2, %g1
    and %i5, -5, %i5
    or %i5, %g1, %i5
    st %i5, [%g0+FLAGS]
    st %g0, [%g0+STREAK]
    ld [%g0+FLAGS], %i5
.Lpublish:
    srl %i5, 2, %i5
    sethi %hi(OUTPUT), %g1
    and %i5, 1, %i5
    or %g1, %lo(OUTPUT), %g1
    st %i5, [%g1]
.Lscore_end:
    ret
     restore
.size group_score, .-group_score

! Invoke the selected frame filter through the secondary table.
.org 0x3b78
dispatch_filter:
    save %sp, -0x68, %sp
    ld [%g0+FILTER_FN], %g1
    call %g1
     nop
    nop
    ret
     restore
.size dispatch_filter, .-dispatch_filter

! Center each column on a clipped mean of selected order statistics.
! Indices in the sorted scratch vector are inclusive and zero based.
.org 0x3b94
center_columns:
    save %sp, -0xb0, %sp
    ldsh [%g0+0x458], %l1
    cmp %l1, 0
    be .Lcenter_columns_done
     nop
    ldub [%g0+LAST_ROW], %g1
    cmp %l1, %g1
    bge .Lcenter_columns_done
     mov 1, %l0
    ldub [%g0+COL_COUNT], %g1
    cmp %l0, %g1
    bg .Lcenter_columns_done
     ldsh [%g0+0x45a], %l2
    mov 1, %o3
.Lcenter_columns_column:
    ldub [%g0+LAST_ROW], %g1
    cmp %o3, %g1
    bg .Lcenter_columns_sort
     sethi %hi(GRID), %g1
    sll %l0, 2, %o5
    or %g1, 0x3a0, %g1
    add %o5, %g1, %o5
    add %o5, 0x38, %o5
    add %fp, -0x50, %o4
.Lcenter_columns_copy:
    ld [%o5], %g1
    st %g1, [%o4]
    add %o3, 1, %o3
    ldub [%g0+LAST_ROW], %g1
    cmp %o3, %g1
    add %o5, 0x38, %o5
    ble .Lcenter_columns_copy
     add %o4, 4, %o4
.Lcenter_columns_sort:
    add %fp, -0x50, %o0
    call sort_samples
     ldub [%g0+LAST_ROW], %o1
    mov %l2, %o3
    cmp %l2, %l1
    bg .Lcenter_columns_divide
     mov 0, %o2
    sll %l2, 2, %g1
    add %g1, %fp, %g1
    add %g1, -0x50, %o5
.Lcenter_columns_sum:
    ld [%o5], %g1
    add %o3, 1, %o3
    add %o2, %g1, %o2
    cmp %o3, %l1
    ble .Lcenter_columns_sum
     add %o5, 4, %o5
.Lcenter_columns_divide:
    sub %l1, %l2, %g1
    add %g1, 1, %g1
    sra %o2, 0x1f, %o5
    wr %o5, 0, %y
    nop
    nop
    nop
    sdiv %o2, %g1, %o2
    ldsh [%g0+0x1ac], %g1
    cmp %o2, %g1
    bl,a .Lcenter_columns_correct
     mov %g1, %o2
.Lcenter_columns_correct:
    mov 1, %o3
    ldub [%g0+LAST_ROW], %g1
    cmp %o3, %g1
    bg .Lcenter_columns_next_col
     sll %l0, 2, %g1
    sethi %hi(GRID), %o0
    add %g1, 0x38, %o4
    or %o0, 0x3a0, %o1
! For positive means preserve nonpositive cells and floor positive results at zero.
.Lcenter_columns_row:
    cmp %o2, 0
    ble .Lcenter_columns_load
     or %o0, 0x3a0, %o5
    ld [%o4+%o5], %g1
    cmp %g1, %o2
    bge,a .Lcenter_columns_subtract
     ld [%o4+%o1], %g1
    cmp %g1, 0
    bg,a .Lcenter_columns_options
     st %g0, [%o4+%o5]
    ba .Lcenter_columns_gain
     ld [%g0+OPTIONS], %g1
.Lcenter_columns_load:
    ld [%o4+%o1], %g1
.Lcenter_columns_subtract:
    sub %g1, %o2, %g1
    st %g1, [%o4+%o1]
.Lcenter_columns_options:
    ld [%g0+OPTIONS], %g1
.Lcenter_columns_gain:
    srl %g1, 0x12, %g1
    andcc %g1, 1, %g0
    be .Lcenter_columns_next_row
     add %o3, 1, %o3
! Optional per-column Q7 gain rounds signed products toward zero.
    ldub [%l0+0x2af], %o5
    ld [%o4+%o1], %g1
    smul %g1, %o5, %g1
    sra %g1, 0x1f, %o5
    srl %o5, 0x19, %o5
    add %g1, %o5, %g1
    sra %g1, 7, %g1
    st %g1, [%o4+%o1]
.Lcenter_columns_next_row:
    ldub [%g0+LAST_ROW], %g1
    cmp %o3, %g1
    ble .Lcenter_columns_row
     add %o4, 0x38, %o4
.Lcenter_columns_next_col:
    add %l0, 1, %l0
    ldub [%g0+COL_COUNT], %g1
    cmp %l0, %g1
    ble .Lcenter_columns_column
     mov 1, %o3
.Lcenter_columns_done:
    ret
     restore
.size center_columns, .-center_columns

! Scale four thresholds by the ratio of two one-based counts.
! A special point reduces the working limit before the point list is cleared.
.org 0x3d3c
scale_thresholds:
    ldub [%g0+0x573], %g1
    ld [%g0+FRAME_GAIN], %o5
    add %g1, 1, %g1
    ldub [%g0+0x57f], %o4
    smul %o5, %g1, %o5
    add %o4, 1, %o4
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %o5, %o4, %o5
    st %o5, [%g0+FRAME_GAIN]
    mov 0, %o3
.Lscale_thresholds_level:
    sll %o3, 2, %g1
    ld [%g0+FRAME_GAIN], %o4
    lduh [%g1+LEVEL_FACTORS], %o5
    smul %o5, %o4, %o5
    srl %o5, 7, %o5
    add %o3, 1, %o3
    cmp %o3, 3
    ble .Lscale_thresholds_level
     st %o5, [%g1+LEVELS]
    ld [%g0+0x3c0], %g1
    cmp %g1, 0
    be .Lscale_thresholds_disable
     mov -0x1000, %g1
    ld [%g0+0x200], %g1
    cmp %g1, 0
    be,a .Lscale_thresholds_special
     ld [%g0+SPECIAL_POINT], %g1
    mov -0x1000, %g1
.Lscale_thresholds_disable:
    st %g1, [%g0+0x52c]
    ld [%g0+SPECIAL_POINT], %g1
.Lscale_thresholds_special:
    cmp %g1, 0
    be .Lscale_thresholds_limit
     ld [%g0+0x288], %g1
    srl %g1, 1, %o5
    srl %g1, 2, %g1
    add %g1, %o5, %g1
.Lscale_thresholds_limit:
    st %g1, [%g0+WORK_LIMIT]
    sethi %hi(0x1f0c), %g1
    jmp %g1+0x30c
    nop
    nop
.size scale_thresholds, .-scale_thresholds

! Walk the grid in row order. Reject low cells and nonmaxima before
! calling the optional filters and classifying each candidate twice.
.org 0x3dec
detect_points:
    save %sp, -0x68, %sp
    ld [%g0+FLAGS], %g1
    andcc %g1, 0x100, %g0
    mov 0, %l6
    bne .Ldetect_points_done
     mov 0, %l3
    ld [%g0+PEAK_HOLD], %g1
    cmp %g1, 0
    be .Ldetect_points_start
     mov 1, %l1
    add %g1, -1, %g1
    st %g1, [%g0+PEAK_HOLD]
.Ldetect_points_start:
    ld [%g0+DRIVE], %g1
    cmp %l1, %g1
    bgu,a .Ldetect_points_counts
     ld [%g0+STRONG_COUNT], %o5
    mov 0xe, %l7
.Ldetect_points_row:
    mov 1, %l2
    ld [%g0+SENSE], %g1
    cmp %l2, %g1
    bgu .Ldetect_points_next_row
     sll %l7, 2, %o5
    sethi %hi(0x14000), %g1
    add %l1, %g1, %l5
    add %o5, 4, %l4
.Ldetect_points_column:
    ld [%g0+POINT_COUNT], %g1
    cmp %g1, 9
    bgu .Ldetect_points_load_count
     sethi %hi(GRID), %g1
    or %g1, 0x3a0, %g1
    ld [%l4+%g1], %o5
    ld [%g0+PEAK_CUTOFF], %g1
    cmp %o5, %g1
    bl .Ldetect_points_next_column
     sethi %hi(0x10000), %g1
    mov %l2, %o0
    call local_peak
     mov %l1, %o1
    cmp %o0, 0
    be .Ldetect_points_next_column
     sethi %hi(0x10000), %g1
    ld [%g0+0xff0], %g1
    cmp %g1, 0
    be,a .Ldetect_points_variation
     ld [%g0+0xfe0], %g1
    mov %l2, %o0
    call %g1
     mov %l1, %o1
    ld [%g0+RING_LEVEL], %g1
    cmp %g1, 0
    bne .Ldetect_points_next_column
     sethi %hi(0x10000), %g1
    ld [%g0+0xfe0], %g1
.Ldetect_points_variation:
    cmp %g1, 0
    be,a .Ldetect_points_ring
     ld [%g0+0xff4], %g1
    mov %l2, %o0
    mov %l1, %o1
    call %g1
     ldub [%g0+0x473], %o2
    ld [%g0+RING_LEVEL], %g1
    cmp %g1, 0
    bne .Ldetect_points_next_column
     sethi %hi(0x10000), %g1
    ld [%g0+0xff4], %g1
.Ldetect_points_ring:
    cmp %g1, 0
    be .Ldetect_points_classify
     mov 0, %l0
    mov %l2, %o0
    call %g1
     mov %l1, %o1
    ld [%g0+RING_LEVEL], %l0
.Ldetect_points_classify:
    mov %l2, %o0
    mov %l1, %o1
    mov %l0, %o2
    call classify_patch
     ldub [%g0+0x473], %o3
    cmp %o0, 0
    be .Ldetect_points_next_column
     sethi %hi(0x10000), %g1
    ld [%g0+0xfe0], %g1
    cmp %g1, 0
    be .Ldetect_points_clear_score
     mov %l2, %o0
    mov %l1, %o1
    call %g1
     mov 0x100, %o2
    ba .Ldetect_points_confirm
     mov %l0, %o2
.Ldetect_points_clear_score:
    st %g0, [%g0+RING_LEVEL]
    mov %l0, %o2
.Ldetect_points_confirm:
    mov %l2, %o0
    mov %l1, %o1
    call classify_patch
     mov 0x100, %o3
    cmp %o0, 0
    be,a .Ldetect_points_flagged
     ld [%g0+POINT_COUNT], %g1
    ld [%g0+RING_LEVEL], %g1
    cmp %g1, 0
    bne,a .Ldetect_points_flagged
     ld [%g0+POINT_COUNT], %g1
! Confirmed contact. Other candidates carry bit 14 in the upper half.
    ld [%g0+0x280], %g1
    ld [%g0+POINT_COUNT], %o4
    st %g1, [%g0+PEAK_HOLD]
    sll %l2, 0x10, %o5
    sll %o4, 2, %g1
    add %o5, %l1, %o5
    st %o5, [%g1+POINTS]
    add %o4, 1, %o4
    st %o4, [%g0+POINT_COUNT]
    ba .Ldetect_points_capacity
     add %l6, 1, %l6
.Ldetect_points_flagged:
    sll %g1, 2, %o5
    st %l5, [%o5+POINTS]
    add %g1, 1, %g1
    st %g1, [%g0+POINT_COUNT]
.Ldetect_points_capacity:
    ld [%g0+POINT_COUNT], %g1
    cmp %g1, 0xa
    bne .Ldetect_points_next_column
     sethi %hi(0x10000), %g1
! At ten contacts save the weakest in %l3 and keep scanning with nine.
    sethi %hi(GRID), %g1
    or %g1, 0x3a0, %o7
    ld [%g0+POINTS], %l3
    mov 1, %o0
    sll %o0, 2, %o1
.Ldetect_points_compare:
    ld [%o1+POINTS], %o2
    and %o2, 0xfff, %o4
    and %l3, 0xfff, %o3
    sll %o4, 3, %g1
    sll %o3, 3, %o5
    sub %g1, %o4, %g1
    sub %o5, %o3, %o5
    srl %o2, 0x10, %o4
    and %o4, 0xfff, %o4
    srl %l3, 0x10, %o3
    add %g1, %g1, %g1
    add %g1, %o4, %g1
    and %o3, 0xfff, %o3
    add %o5, %o5, %o5
    sll %g1, 2, %g1
    add %o5, %o3, %o5
    ld [%g1+%o7], %o4
    sll %o5, 2, %o5
    ld [%o5+%o7], %g1
    cmp %o4, %g1
    bge,a .Ldetect_points_advance
     st %o2, [%o1+0x70c]
    st %l3, [%o1+0x70c]
    mov %o2, %l3
.Ldetect_points_advance:
    add %o0, 1, %o0
    ld [%g0+POINT_COUNT], %g1
    cmp %o0, %g1
    bcs,a .Ldetect_points_compare
     sll %o0, 2, %o1
    add %g1, -1, %g1
    st %g1, [%g0+POINT_COUNT]
    sll %g1, 2, %g1
    st %g0, [%g1+POINTS]
    sethi %hi(0x10000), %g1
.Ldetect_points_next_column:
    add %l5, %g1, %l5
    add %l2, 1, %l2
    ld [%g0+SENSE], %g1
    cmp %l2, %g1
    bleu .Ldetect_points_column
     add %l4, 4, %l4
.Ldetect_points_next_row:
    add %l1, 1, %l1
    ld [%g0+DRIVE], %g1
    cmp %l1, %g1
    bleu .Ldetect_points_row
     add %l7, 0xe, %l7
! Restore the last displaced candidate when the scan finishes.
    cmp %l3, 0
    be,a .Ldetect_points_counts
     ld [%g0+STRONG_COUNT], %o5
    ld [%g0+POINT_COUNT], %o5
    cmp %o5, 9
    bgu,a .Ldetect_points_counts
     ld [%g0+STRONG_COUNT], %o5
    sll %o5, 2, %g1
    st %l3, [%g1+POINTS]
    add %o5, 1, %g1
    st %g1, [%g0+POINT_COUNT]
.Ldetect_points_load_count:
    ld [%g0+STRONG_COUNT], %o5
.Ldetect_points_counts:
    cmp %l6, %o5
    bg .Ldetect_points_hold
     mov %l6, %g1
    ld [%g0+POINT_COUNT], %g1
    cmp %o5, %g1
    bleu,a .Ldetect_points_hold
     mov %o5, %g1
.Ldetect_points_hold:
    cmp %l6, 0
    be .Ldetect_points_decay
     st %g1, [%g0+STRONG_COUNT]
    ba .Ldetect_points_save_hold
     ld [%g0+0x1f8], %g1
.Ldetect_points_decay:
    cmp %g1, 0
    be,a .Ldetect_points_active
     ld [%g0+STRONG_COUNT], %g1
    ld [%g0+STRONG_HOLD], %g1
    cmp %g1, 0
    be,a .Ldetect_points_reload
     st %g0, [%g0+STRONG_COUNT]
    add %g1, 1, %g1
.Ldetect_points_save_hold:
    st %g1, [%g0+STRONG_HOLD]
.Ldetect_points_reload:
    ld [%g0+STRONG_COUNT], %g1
.Ldetect_points_active:
    cmp %g1, 0
    be .Ldetect_points_done
     nop
    ld [%g0+FLAGS], %g1
    or %g1, 0x40, %g1
    st %g1, [%g0+FLAGS]
.Ldetect_points_done:
    ret
     restore
.size detect_points, .-detect_points

! For a > b return trunc((a-b)*gain/128), otherwise zero.
.org 0x4140
edge_gain:
    sub %o0, %o1, %g1
    smul %g1, %o2, %o5
    sra %o5, 31, %g1
    cmp %o0, %o1
    srl %g1, 25, %g1
    ble .Lreturn
     mov 0, %o0
    add %o5, %g1, %g1
    sra %g1, 7, %o0
.Lreturn:
    retl
     nop
.size edge_gain, .-edge_gain

! Extend the four sides of the sample grid using per-side gains.
! Rows have fourteen words, including the two border cells.
.set STRIDE, 14*4
.set GAIN, 0x28c
.set LAST_ROW, 0x17f
extend_grid:
    save %sp, -104, %sp
    call compact_points
     mov 1, %l4
    ldub [%g0+LAST_ROW], %g1
    cmp %g1, -1
    be .Lcolumns
     mov 7, %l3
.Lrow:
    sethi %hi(GRID), %l1
    sll %l3, 3, %l0
    or %l1, %lo(GRID+8), %g1
    or %l1, %lo(GRID+4), %l2
    ld [%l0+%g1], %o1
    ldub [%g0+GAIN], %o2
    call edge_gain
     ld [%l0+%l2], %o0
    or %l1, %lo(GRID), %o5
    st %o0, [%l0+%o5]
    ld [%g0+SENSE], %g1
    add %l3, %l3, %l0
    add %l0, %g1, %l0
    sll %l0, 2, %l0
    or %l1, %lo(GRID-4), %l1
    ld [%l0+%o5], %o0
    ld [%l0+%l1], %o1
    call edge_gain
     ldub [%g0+GAIN+1], %o2
    st %o0, [%l0+%l2]
    ldub [%g0+LAST_ROW], %g1
    add %l4, 1, %l4
    add %g1, 1, %g1
    cmp %l4, %g1
    bleu .Lrow
     add %l3, 7, %l3
.Lcolumns:
    mov 1, %l3
    ld [%g0+SENSE], %g1
    cmp %l3, %g1
    bgu .Lend
     sethi %hi(GRID), %l1
.Lcol:
    sethi %hi(GRID+2*STRIDE), %g1
    sll %l3, 2, %l0
    or %l1, %lo(GRID+STRIDE), %l2
    or %g1, %lo(GRID+2*STRIDE), %g1
    ld [%l0+%g1], %o1
    ldub [%g0+GAIN+2], %o2
    call edge_gain
     ld [%l0+%l2], %o0
    or %l1, %lo(GRID), %o5
    st %o0, [%l0+%o5]
    ld [%g0+DRIVE], %g1
    sll %g1, 3, %l0
    sub %l0, %g1, %l0
    add %l0, %l0, %l0
    add %l0, %l3, %l0
    sll %l0, 2, %l0
    or %l1, %lo(GRID-STRIDE), %l1
    ld [%l0+%o5], %o0
    ld [%l0+%l1], %o1
    call edge_gain
     ldub [%g0+GAIN+3], %o2
    st %o0, [%l0+%l2]
    add %l3, 1, %l3
    ld [%g0+SENSE], %g1
    cmp %l3, %g1
    bleu .Lcol
     sethi %hi(GRID), %l1
.Lend:
    ret
     restore
.size extend_grid, .-extend_grid

! Compare variation of the selected and active frames. Gate baseline
! updates on the controller state and a mode-specific tick interval.
.org 0x4278
adapt_baseline:
    save %sp, -0x78, %sp
    ld [%g0+0xfe4], %g1
    call %g1
     ld [%g0+FRAME_PTR], %o0
! Smooth the first score with a weight of 15/16 on its previous value.
    ld [%g0+SMOOTH_SCORE], %o5
    sll %o5, 4, %g1
    sub %g1, %o5, %g1
    ld [%g0+RING_LEVEL], %l0
    add %l0, %g1, %g1
    srl %g1, 4, %g1
    st %g1, [%g0+SMOOTH_SCORE]
    sethi %hi(ACTIVE), %o0
    ld [%g0+0xfe4], %g1
    call %g1
     or %o0, 0x40, %o0
    ldub [%g0+FRAME_COLS], %g1
    ldub [%g0+FRAME_ROWS], %o5
    smul %o5, %g1, %o5
    ld [%g0+RING_LEVEL], %g1
    add %g1, %o5, %g1
    st %g1, [%g0+RING_LEVEL]
    ld [%g0+RING_LEVEL], %o5
    ld [%g0+SMOOTH_SCORE], %g1
    cmp %o5, %g1
    bleu,a .Ladapt_baseline_mark
     ld [%g0+FLAGS], %g1
    ld [%g0+RING_LEVEL], %g1
    cmp %g1, %l0
    bleu .Ladapt_baseline_mark
     ld [%g0+FLAGS], %g1
    cmp %l0, 0
    be .Ladapt_baseline_mark
     nop
    and %g1, -0x81, %g1
    st %g1, [%g0+FLAGS]
    ld [%g0+REFERENCE_TIMER], %g1
    cmp %g1, 0
    bl,a .Ladapt_baseline_mode
     st %g0, [%g0+REFERENCE_TIMER]
    ba .Ladapt_baseline_select
     ldub [%g0+0x54e], %g1
.Ladapt_baseline_mark:
    or %g1, 0x80, %g1
    st %g1, [%g0+FLAGS]
.Ladapt_baseline_mode:
    ldub [%g0+0x54e], %g1
.Ladapt_baseline_select:
    cmp %g0, %g1
    subx %g0, 0, %g1
    and %g1, -2, %l0
    ld [%g0+FLAGS], %o4
    srl %o4, 0x10, %g1
    andcc %g1, 1, %g0
    be .Ladapt_baseline_normal
     add %l0, 3, %l0
    sethi %hi(0x60000), %g1
    and %o4, %g1, %g1
    sethi %hi(0x20000), %o5
    cmp %g1, %o5
    be,a .Ladapt_baseline_done
     st %g0, [%g0+ADAPT_TICKS]
    ld [%g0+0x160], %g1
    andcc %g1, 0x40, %g0
    be .Ladapt_baseline_period
     mov 0, %l0
    ld [%g0+HOLD_LEFT], %g1
    cmp %g1, 0
    be .Ladapt_baseline_period
     mov 2, %l0
    ba .Ladapt_baseline_period
     mov 0, %l0
.Ladapt_baseline_normal:
    sethi %hi(PERIPH), %g1
    or %g1, 0x30, %g1
    ld [%g1], %o5
    ld [%g0+0x570], %g1
    cmp %o5, %g1
    bne,a .Ladapt_baseline_done
     st %g0, [%g0+ADAPT_TICKS]
    ld [%g0+0x200], %g1
    cmp %g1, 0
    bne,a .Ladapt_baseline_done
     st %g0, [%g0+ADAPT_TICKS]
    ld [%g0+TRACK_STATE], %o5
    sethi %hi(0x1c00), %g1
    andcc %o5, %g1, %g0
    bne,a .Ladapt_baseline_done
     st %g0, [%g0+ADAPT_TICKS]
    andcc %o4, 1, %g0
    bne,a .Ladapt_baseline_done
     st %g0, [%g0+ADAPT_TICKS]
    ld [%g0+HISTORY], %o5
    ld [%g0+0x1dc], %g1
    cmp %o5, %g1
    bcs,a .Ladapt_baseline_points
     ld [%g0+POINT_COUNT], %g1
    ld [%g0+REQUEST], %g1
    srl %g1, 0xe, %g1
    andcc %g1, 1, %g0
    bne .Ladapt_baseline_strong
     andcc %o4, 0x40, %g0
    ld [%g0+POINT_COUNT], %g1
.Ladapt_baseline_points:
    cmp %g1, 0
    be,a .Ladapt_baseline_enabled
     ldub [%l0+ADAPT_PERIODS], %g1
    andcc %o4, 0x80, %g0
    be,a .Ladapt_baseline_enabled
     ldub [%l0+ADAPT_PERIODS], %g1
    andcc %o4, 0x40, %g0
.Ladapt_baseline_strong:
    bne,a .Ladapt_baseline_done
     st %g0, [%g0+ADAPT_TICKS]
.Ladapt_baseline_period:
    ldub [%l0+ADAPT_PERIODS], %g1
.Ladapt_baseline_enabled:
    cmp %g1, 0
    be,a .Ladapt_baseline_done
     st %g0, [%g0+ADAPT_TICKS]
    ld [%g0+ADAPT_TICKS], %g1
    add %g1, 1, %o4
    ld [%g0+0x700], %g1
    ldub [%g0+0x169], %o5
    st %o4, [%g0+ADAPT_TICKS]
    cmp %g1, %o5
    ble .Ladapt_baseline_ordinary
     ldub [%l0+ADAPT_PERIODS], %g1
    and %g1, 0xff, %g1
    ldub [%g0+0x168], %o5
    smul %g1, %o5, %g1
    cmp %o4, %g1
    bl .Ladapt_baseline_done
     nop
    ba .Ladapt_baseline_update
     st %g0, [%g0+ADAPT_TICKS]
.Ladapt_baseline_ordinary:
    and %g1, 0xff, %g1
    cmp %o4, %g1
    bl .Ladapt_baseline_done
     nop
    st %g0, [%g0+ADAPT_TICKS]
! Build a cursor for follow_sample with separate rise and fall shifts.
.Ladapt_baseline_update:
    ldub [%l0+RISE_SHIFTS], %g1
    st %g1, [%fp-0x14]
    ldub [%l0+FALL_SHIFTS], %g1
    st %g1, [%fp-0x10]
    mov 0, %l0
    ldub [%g0+FRAME_COLS], %g1
    cmp %l0, %g1
    bcc .Ladapt_baseline_done
     nop
    ldub [%l0+COLUMN_MAP], %g1
.Ladapt_baseline_column:
    st %g1, [%fp-0x18]
    mov 0, %l1
.Ladapt_baseline_row:
    ldub [%g0+FRAME_ROWS], %g1
    cmp %l1, %g1
    bcc,a .Ladapt_baseline_next_column
     add %l0, 1, %l0
    call follow_sample
     add %fp, -0x18, %o0
    ba .Ladapt_baseline_row
     add %l1, 1, %l1
.Ladapt_baseline_next_column:
    ldub [%g0+FRAME_COLS], %g1
    cmp %l0, %g1
    bcs,a .Ladapt_baseline_column
     ldub [%l0+COLUMN_MAP], %g1
.Ladapt_baseline_done:
    ret
     restore
.size adapt_baseline, .-adapt_baseline

! On the first active frame publish the scan parameter. Reload the hold
! count on contact and decay it once per empty frame.
.org 0x44f0
contact_hold:
    ld [%g0+HOLD_FRAMES], %o1
    cmp %o1, 0
    be .Lcontact_hold_done
     nop
    lduh [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    bne .Lcontact_hold_done
     nop
    ld [%g0+POINT_COUNT], %g1
    cmp %g1, 0
    bne .Lcontact_hold_contact
     ld [%g0+HOLD_LEFT], %g1
    cmp %g1, 0
    be .Lcontact_hold_done
     add %g1, -1, %o5
    ba .Lcontact_hold_done
     st %o5, [%g0+HOLD_LEFT]
.Lcontact_hold_contact:
    sethi %hi(0x80010000), %o2
    sethi %hi(PERIPH), %o5
    or %o2, 1, %o4
    cmp %g1, 0
    bne .Lcontact_hold_reload
     or %o5, 0x70, %o3
    st %o4, [%o5]
    ld [%g0+0x298], %g1
    st %g1, [%o3]
    st %o2, [%o5]
.Lcontact_hold_reload:
    st %o1, [%g0+HOLD_LEFT]
.Lcontact_hold_done:
    retl
     nop
.size contact_hold, .-contact_hold

! Pack x-1, x+1, y-1 and y+1 into the point metadata. Preserve the
! existing bounds for points with bit 12 set.
.org 0x4568
point_bounds:
    mov 0, %o1
    ld [%g0+POINT_COUNT], %g1
    cmp %o1, %g1
    bcc .Lpoint_bounds_done
     sll %o1, 2, %o0
.Lpoint_bounds_point:
    ld [%o0+POINTS], %o2
    and %o2, 0xfff, %g1
    srl %o2, 0x10, %o3
    add %g1, 1, %o4
    and %o3, 0xfff, %o3
    add %g1, -1, %g1
    sll %g1, 0x18, %g1
    sll %o4, 0x10, %o4
    add %o3, -1, %o5
    add %g1, %o4, %g1
    sll %o5, 8, %o5
    add %g1, %o5, %g1
    add %g1, %o3, %g1
    srl %o2, 0xc, %o2
    add %o1, 1, %o1
    andcc %o2, 1, %g0
    bne .Lpoint_bounds_next
     add %g1, 1, %g1
    st %g1, [%o0+META]
.Lpoint_bounds_next:
    ld [%g0+POINT_COUNT], %g1
    cmp %o1, %g1
    bcs .Lpoint_bounds_point
     sll %o1, 2, %o0
.Lpoint_bounds_done:
    retl
     nop
.size point_bounds, .-point_bounds

! Compute each contact centroid over its inclusive bounds. Use only
! positive weights. Callers must supply a nonzero total weight.
.org 0x45e0
weighted_centers:
    save %sp, -0x68, %sp
    mov 0, %o1
    ld [%g0+POINT_COUNT], %g1
    cmp %o1, %g1
    bcc .Lweighted_centers_finish
     mov 0, %o2
.Lweighted_centers_point:
    sll %o1, 2, %i5
    ldub [%i5+META], %i2
    ldub [%i5+META+1], %g1
    cmp %i2, %g1
    mov 0, %o3
    mov 0, %o7
    bg .Lweighted_centers_divide
     mov 0, %o5
    sll %i2, 3, %g1
    sub %g1, %i2, %i4
    sethi %hi(GRID), %g1
    or %g1, 0x3a0, %o0
.Lweighted_centers_row:
    ldub [%i5+META+3], %g1
    ldub [%i5+META+2], %i3
    cmp %i3, %g1
    bg .Lweighted_centers_next_row
     add %i4, %i4, %g1
    add %g1, %i3, %g1
    sll %g1, 2, %g1
    add %g1, %o0, %g1
    ldub [%o2+META+3], %o4
    ld [%g1], %i5
.Lweighted_centers_column:
    smul %i5, %i3, %i0
    add %g1, 4, %g1
    add %i3, 1, %i3
    cmp %i5, 0
    ble .Lweighted_centers_skip
     smul %i5, %i2, %i1
    add %o7, %i1, %o7
    add %o5, %i0, %o5
    add %o3, %i5, %o3
.Lweighted_centers_skip:
    cmp %i3, %o4
    ble,a .Lweighted_centers_column
     ld [%g1], %i5
.Lweighted_centers_next_row:
    sll %o1, 2, %i5
    add %i2, 1, %i2
    ldub [%i5+META+1], %g1
    cmp %i2, %g1
    ble .Lweighted_centers_row
     add %i4, 7, %i4
! Scale row and column moments to 64 units per cell before division.
.Lweighted_centers_divide:
    sll %o5, 6, %i5
    sll %o7, 6, %i4
    ld [%o2+POINTS], %g1
    sra %i4, 0x1f, %o5
    wr %o5, 0, %y
    nop
    nop
    nop
    sdiv %i4, %o3, %i4
    sra %i5, 0x1f, %o5
    wr %o5, 0, %y
    nop
    nop
    nop
    sdiv %i5, %o3, %i5
    srl %g1, 0xc, %g1
    andcc %g1, 1, %g0
! Subtract half a cell. Flagged points can shift by another full cell.
    add %i4, -0x20, %o7
    be .Lweighted_centers_clamp
     add %i5, -0x20, %o5
    ld [%g0+0x37c], %g1
    cmp %g1, 0
    be,a .Lweighted_centers_clamp
     add %i4, -0x60, %o7
    add %i5, -0x60, %o5
.Lweighted_centers_clamp:
    cmp %o7, 0
    ble,a .Lweighted_centers_col_min
     mov 1, %o7
.Lweighted_centers_col_min:
    cmp %o5, 0
    ble,a .Lweighted_centers_row_max
     mov 1, %o5
.Lweighted_centers_row_max:
    ldub [%g0+LAST_ROW], %g1
    sll %g1, 6, %g1
    cmp %o7, %g1
    bge,a .Lweighted_centers_col_max
     add %g1, -1, %o7
.Lweighted_centers_col_max:
    ldub [%g0+COL_COUNT], %g1
    sll %g1, 6, %g1
    cmp %o5, %g1
    bge,a .Lweighted_centers_pack
     add %g1, -1, %o5
! Keep the high four bits of each halfword.
.Lweighted_centers_pack:
    ld [%o2+POINTS], %i5
    sll %o7, 0x10, %g1
    sethi %hi(0xf000f000), %i4
    add %g1, %o5, %g1
    and %i5, %i4, %i5
    add %g1, %i5, %g1
    st %g1, [%o2+POINTS]
    add %o1, 1, %o1
    ld [%g0+POINT_COUNT], %g1
    cmp %o1, %g1
    bcs .Lweighted_centers_point
     add %o2, 4, %o2
.Lweighted_centers_finish:
    call service_tag
     restore %g0, 0x5a, %o0
    nop
.size weighted_centers, .-weighted_centers

! Maintain a sixteen-position history for isolated contacts. Only a new
! position outside the distance threshold updates the saved reference.
.org 0x4778
update_reference:
    save %sp, -0x68, %sp
    ld [%g0+FLAGS], %o4
    srl %o4, 0xc, %g1
    andcc %g1, 1, %g0
    bne .Lupdate_reference_done
     nop
    ldub [%g0+0x54d], %g1
    cmp %g1, 0
    bne .Lupdate_reference_done
     nop
    ldub [%g0+0x54e], %g1
    cmp %g1, 0
    be .Lupdate_reference_done
     nop
    ld [%g0+PERIOD], %g1
    smul %g1, 0xfa, %g1
    ld [%g0+PHASE], %o5
    cmp %o5, %g1
    bcs .Lupdate_reference_done
     nop
    ld [%g0+REFERENCE_TIMER], %o3
    cmp %o3, 0
    bg .Lupdate_reference_timer
     add %o3, -1, %g1
    ld [%g0+POINT_COUNT], %g1
    cmp %g1, 1
    bne,a .Lupdate_reference_done
     st %g0, [%g0+REFERENCE_TIMER]
    ld [%g0+POINTS], %g1
    cmp %g1, 0
    bne .Lupdate_reference_elapsed
     andcc %o4, 0x40, %g0
    ba .Lupdate_reference_done
     st %g0, [%g0+REFERENCE_TIMER]
.Lupdate_reference_elapsed:
    bne,a .Lupdate_reference_threshold
     ld [%g0+0x39c], %o4
    cmp %o3, 0
    bl .Lupdate_reference_timer
     add %o3, 1, %g1
    ld [%g0+0x39c], %o4
.Lupdate_reference_threshold:
    sethi %hi(65535), %g1
    srl %o4, 0x10, %o5
    or %g1, 0x3ff, %g1
    and %o4, %g1, %o4
! Wait until the signed timer falls below -(upper + lower + 1).
    xnor %g0, %o5, %o5
    sub %o5, %o4, %o5
    cmp %o3, %o5
    bl .Lupdate_reference_validate
     sethi %hi(0xa5a55a5a), %g1
    add %o3, -1, %g1
.Lupdate_reference_timer:
    ba .Lupdate_reference_done
     st %g1, [%g0+REFERENCE_TIMER]
.Lupdate_reference_validate:
    or %g1, 0x25a, %o5
    ld [%g0+VALID], %g1
    cmp %g1, %o5
    be .Lupdate_reference_begin
     mov 0, %l0
    st %o5, [%g0+VALID]
    st %g0, [%g0+HISTORY]
.Lupdate_reference_begin:
    sll %l0, 2, %g1
.Lupdate_reference_prior:
    add %g1, 0x610, %o1
    ld [%g1+PREVIOUS_CENTERS], %g1
    mov 0x710, %o0
    cmp %g1, 0
    be .Lupdate_reference_next
     add %l0, 1, %l0
    call distance2
     nop
! Squared spacing threshold is 64 times the squared grid diagonal.
    ld [%g0+DRIVE], %g1
    ld [%g0+SENSE], %o5
    smul %g1, %g1, %g1
    smul %o5, %o5, %o5
    add %g1, %o5, %g1
    sll %g1, 6, %g1
    cmp %o0, %g1
    bcs .Lupdate_reference_done
     nop
.Lupdate_reference_next:
    cmp %l0, 0xf
    bleu .Lupdate_reference_prior
     sll %l0, 2, %g1
    sethi %hi(0x107ac00), %g1
    st %g1, [%g0+REFERENCE_TIMER]
    mov 0xf, %l0
.Lupdate_reference_shift:
    sll %l0, 2, %o5
    ld [%o5+0x60c], %g1
    addcc %l0, -1, %l0
    bne .Lupdate_reference_shift
     st %g1, [%o5+PREVIOUS_CENTERS]
    ld [%g0+HISTORY], %o5
    ld [%g0+POINTS], %g1
    st %g1, [%g0+PREVIOUS_CENTERS]
    cmp %o5, 0xf
    bg .Lupdate_reference_average
     mov 0xf, %o0
    mov %o5, %o0
! Cap the previous weight at fifteen. Average each halfword separately
! for 108 pairs across the active frame.
.Lupdate_reference_average:
    sethi %hi(SAVED), %g1
    or %g1, 0x330, %o7
    add %g1, 0x800, %g1
    or %g1, 0x40, %l1
    sethi %hi(65535), %g1
    or %g1, 0x3ff, %l3
    add %o0, 1, %o1
    mov 0, %l0
    mov %o7, %l2
.Lupdate_reference_pair:
    sll %l0, 2, %o3
    add %o7, %o3, %g1
    lduh [%g1+2], %o5
    add %l1, %o3, %o4
    lduh [%o4+2], %o2
    lduh [%o7+%o3], %g1
    lduh [%l1+%o3], %o4
    smul %g1, %o0, %g1
    smul %o5, %o0, %o5
    add %g1, %o4, %g1
    add %o5, %o2, %o5
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %g1, %o1, %g1
    wr %g0, %g0, %y
    nop
    nop
    nop
    udiv %o5, %o1, %o5
    sll %g1, 0x10, %g1
    and %o5, %l3, %o5
    add %g1, %o5, %g1
    add %l0, 1, %l0
    cmp %l0, 0x6b
    bleu .Lupdate_reference_pair
     st %g1, [%o3+%l2]
    st %o1, [%g0+HISTORY]
.Lupdate_reference_done:
    ret
     restore
.size update_reference, .-update_reference

! Return a bit per nonempty point strictly inside the squared radius.
.org 0x4994
nearby_points:
    save %sp, -0x68, %sp
    mov 0, %l1
    ld [%g0+POINT_COUNT], %g1
    cmp %l1, %g1
    mov 0, %l0
.Lnearby_points_test:
    bcc .Lnearby_points_done
     sll %l0, 2, %g1
    add %g1, 0x710, %o1
    ld [%g1+POINTS], %g1
    cmp %g1, 0
    be .Lnearby_points_advance
     mov %i0, %o0
    call distance2
     nop
    mov 1, %g1
    cmp %o0, %i1
    bcc .Lnearby_points_advance
     sll %g1, %l0, %g1
    or %l1, %g1, %l1
.Lnearby_points_advance:
    add %l0, 1, %l0
    ld [%g0+POINT_COUNT], %g1
    ba .Lnearby_points_test
     cmp %l0, %g1
.Lnearby_points_done:
    ret
     restore %g0, %l1, %o0
.size nearby_points, .-nearby_points

! Walk the four orthogonal neighbors and the center until one qualifies.
! The signed offset pairs overlap by one byte on successive iterations.
.org 0x49f8
probe_cross:
    save %sp, -0x70, %sp
    sethi %hi(0xff0000), %g1
    or %g1, 1, %g1
    st %g1, [%fp-0x10]
    st %g0, [%fp-0xc]
    mov 0, %l0
    add %fp, -8, %g1
.Lprobe_cross_offset:
    add %l0, %g1, %g1
    ldsb [%g1-7], %o1
    ldsb [%g1-8], %o0
    add %i0, %o0, %o0
    add %i1, %o1, %o1
    mov 0, %o2
    call classify_patch
     mov %i2, %o3
    cmp %o0, 0
    be .Lprobe_cross_next
     add %l0, 1, %l0
    ba .Lprobe_cross_done
     mov 1, %i0
.Lprobe_cross_next:
    cmp %l0, 4
    ble .Lprobe_cross_offset
     add %fp, -8, %g1
    mov 0, %i0
.Lprobe_cross_done:
    ret
     restore
.size probe_cross, .-probe_cross

! Match current points against twenty position and lifetime pairs.
! Slot zero is reserved. %l7 accumulates the mask of matched inputs.
.org 0x4a60
track_points:
    save %sp, -0x68, %sp
    lduh [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    mov 0, %i4
    mov 0, %i5
    be .Ltrack_points_select
     mov 0, %l7
    ba .Ltrack_points_service
     ld [%g0+0x354], %l6
.Ltrack_points_select:
    ld [%g0+REQUEST], %g1
    andcc %g1, 0x200, %g0
    bne,a .Ltrack_points_alternate
     ld [%g0+TRACK_STATE], %g1
    sethi %hi(ALT_MARK), %g1
    ld [%g0+VALID], %o5
    or %g1, 0x25a, %g1
    cmp %o5, %g1
    bne .Ltrack_points_flags
     ld [%g0+0x3c8], %g1
    andcc %g1, 0x800, %g0
    bne,a .Ltrack_points_alternate
     ld [%g0+TRACK_STATE], %g1
    ld [%g0+0x3c8], %g1
.Ltrack_points_flags:
    andcc %g1, 0x400, %g0
    be,a .Ltrack_points_service
     ld [%g0+0x2ac], %l6
    ld [%g0+TRACK_STATE], %g1
.Ltrack_points_alternate:
    andcc %g1, 0x200, %g0
    bne .Ltrack_points_alt_radius
     mov 1, %i4
! Dispatch through the saved-frame and scan callbacks once per state.
    sethi %hi(SAVED), %o1
    or %o1, 0x330, %o1
    ld [%g0+0xfd0], %g1
    call %g1
     ld [%g0+0x590], %o0
    ld [%g0+0xfbc], %g1
    call %g1
     nop
    ld [%g0+TRACK_STATE], %g1
    or %g1, 0x200, %g1
    st %g1, [%g0+TRACK_STATE]
.Ltrack_points_alt_radius:
    ba .Ltrack_points_service
     ld [%g0+0x3a0], %l6
.Ltrack_points_rescan:
    ld [%g0+REQUEST], %g1
    sethi %hi(REQUEST_RESCAN), %o5
    or %g1, %o5, %g1
    ba .Ltrack_points_matched
     st %g1, [%g0+REQUEST]
.Ltrack_points_service:
    call service_tag
     mov 0xaa, %o0
! Suppress matching when the age limit or mode disables tracking.
    ld [%g0+0x500], %o5
    ld [%g0+0x2d0], %g1
    cmp %o5, %g1
    bgu,a .Ltrack_points_init
     mov 1, %i5
    ld [%g0+0x200], %g1
    cmp %g0, %g1
    addx %g0, 0, %o5
    cmp %g0, %l6
    subx %g0, -1, %g1
    orcc %o5, %g1, %g0
    bne,a .Ltrack_points_init
     mov 1, %i5
    ld [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    be .Ltrack_points_first
     mov 0, %l5
    mov 1, %i5
.Ltrack_points_init:
    mov 0, %l5
.Ltrack_points_first:
    sll %l5, 3, %l2
.Ltrack_points_slot:
    ld [%l2+TRACKS], %g1
    cmp %g1, 0
    be,a .Ltrack_points_more
     add %l5, 1, %l5
    cmp %l5, 0
    bne .Ltrack_points_normal
     cmp %i5, 0
    ld [%g0+SPECIAL_POINT], %g1
    cmp %g1, 0
    bne .Ltrack_points_mask
     sethi %hi(0x80000000), %l4
    ba .Ltrack_points_mask
     mov 0, %l4
.Ltrack_points_normal:
    be .Ltrack_points_distance
     add %l2, 0x760, %o0
    st %g0, [%l2+TRACKS+4]
    ba .Ltrack_points_advance
     st %g0, [%l2+TRACKS]
.Ltrack_points_distance:
    call nearby_points
     mov %l6, %o1
    mov %o0, %l4
.Ltrack_points_mask:
    cmp %l4, 0
    be .Ltrack_points_discard
     or %l7, %l4, %l7
! Count down the low halfword of the lifetime before expiration handling.
    lduh [%l2+TRACKS+6], %g1
    cmp %g1, 0
    be .Ltrack_points_expired
     cmp %l5, 0
    ld [%l2+TRACKS+4], %g1
    add %g1, -1, %g1
    st %g1, [%l2+TRACKS+4]
    lduh [%l2+TRACKS+6], %g1
    cmp %g1, 0
    bne,a .Ltrack_points_more
     add %l5, 1, %l5
    cmp %l5, 0
.Ltrack_points_expired:
    bne .Ltrack_points_mode
     sethi %hi(0x1000000), %o5
    ld [%g0+REQUEST], %g1
    or %g1, %o5, %g1
    ba .Ltrack_points_advance
     st %g1, [%g0+REQUEST]
.Ltrack_points_mode:
    lduh [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    be .Ltrack_points_request
     mov -1, %g1
    st %g0, [%l2+TRACKS+4]
    st %g0, [%l2+TRACKS]
    ba .Ltrack_points_advance
     st %g1, [%g0+0x700]
.Ltrack_points_request:
    cmp %i4, 0
    be .Ltrack_points_rescan
     mov 0, %l3
.Ltrack_points_member:
    ld [%g0+POINT_COUNT], %g1
    cmp %l3, %g1
    bcc .Ltrack_points_remaining
     srl %l4, %l3, %g1
    andcc %g1, 1, %g0
    be .Ltrack_points_next
     sll %l3, 2, %o5
! Convert packed coordinates into grid indices with a 64 or 128 unit pitch.
    ld [%g0+0x2f4], %g1
    srl %g1, 8, %g1
    cmp %g1, 2
    bleu .Ltrack_points_fine
     lduh [%g0+0x46e], %o2
    ld [%o5+POINTS], %g1
    srl %g1, 0x17, %o5
    and %g1, 0xfff, %g1
    sra %g1, 7, %g1
    ba .Ltrack_points_probe
     and %o5, 0x1f, %o5
.Ltrack_points_fine:
    ld [%o5+POINTS], %g1
    srl %g1, 0x16, %o5
    and %g1, 0xfff, %g1
    sra %g1, 6, %g1
    and %o5, 0x3f, %o5
.Ltrack_points_probe:
    add %g1, 1, %l1
    add %o5, 1, %l0
    sll %o2, 0x10, %o2
    mov %l0, %o1
    srl %o2, 0x10, %o2
    call probe_cross
     mov %l1, %o0
    cmp %o0, 0
    mov %l0, %o1
    bne .Ltrack_points_remove_bit
     mov %l1, %o0
    lduh [%g0+0x46c], %g1
    orcc %g1, 0, %o2
    be,a .Ltrack_points_retry
     ld [%g0+REQUEST], %g1
    ld [%g0+FLAGS], %g1
    andcc %g1, 0x80, %g0
    be,a .Ltrack_points_retry
     ld [%g0+REQUEST], %g1
    call probe_cross
     nop
    cmp %o0, 0
    be,a .Ltrack_points_retry
     ld [%g0+REQUEST], %g1
.Ltrack_points_remove_bit:
    mov 1, %g1
    sll %g1, %l3, %g1
    ba .Ltrack_points_next
     andn %l4, %g1, %l4
.Ltrack_points_retry:
    sethi %hi(REQUEST_RESCAN), %o5
    or %g1, %o5, %g1
    st %g1, [%g0+REQUEST]
    ba .Ltrack_points_remaining
     st %g0, [%g0+0x6e8]
.Ltrack_points_next:
    ba .Ltrack_points_member
     add %l3, 1, %l3
.Ltrack_points_remaining:
    cmp %l4, 0
    bne,a .Ltrack_points_more
     add %l5, 1, %l5
.Ltrack_points_discard:
    st %g0, [%l2+TRACKS+4]
    st %g0, [%l2+TRACKS]
.Ltrack_points_advance:
    add %l5, 1, %l5
.Ltrack_points_more:
    cmp %l5, 0x13
    ble .Ltrack_points_slot
     sll %l5, 3, %l2
.Ltrack_points_matched:
    cmp %l7, 0
    be,a .Ltrack_points_special
     st %g0, [%g0+0x6e8]
.Ltrack_points_special:
    ld [%g0+SPECIAL_POINT], %g1
    cmp %g1, 0
    be .Ltrack_points_insert
     cmp %i5, 0
    ld [%g0+TRACKS], %g1
    cmp %g1, 0
    bne .Ltrack_points_insert
     cmp %i5, 0
    sethi %hi(0x1000), %g1
    st %g1, [%g0+TRACKS]
    ld [%g0+0x248], %g1
    st %g1, [%g0+TRACKS+4]
.Ltrack_points_insert:
    bne .Ltrack_points_done
     mov 0, %l5
! Skip flagged or already matched points. Allocate the first vacant slot.
    ld [%g0+POINT_COUNT], %g1
    cmp %l5, %g1
    bcc .Ltrack_points_done
     mov 1, %o3
    sll %l5, 2, %o4
.Ltrack_points_input:
    ld [%o4+POINTS], %g1
    srl %g1, 0xc, %g1
    andcc %g1, 1, %g0
    bne,a .Ltrack_points_next_input
     add %l5, 1, %l5
    sll %o3, %l5, %g1
    andcc %l7, %g1, %g0
    bne,a .Ltrack_points_next_input
     add %l5, 1, %l5
    mov 1, %l3
    sll %l3, 3, %o5
.Ltrack_points_find:
    ld [%o5+TRACKS], %g1
    cmp %g1, 0
    bne .Ltrack_points_search
     add %l3, 1, %l3
    ld [%o4+POINTS], %g1
    st %g1, [%o5+TRACKS]
    lduh [%g0+FLAGS], %g1
    andcc %g1, 1, %g0
    be .Ltrack_points_choose_lifetime
     cmp %i4, 0
    ba .Ltrack_points_store_lifetime
     ld [%g0+0x358], %g1
.Ltrack_points_choose_lifetime:
    be,a .Ltrack_points_store_lifetime
     ld [%g0+0x378], %g1
    ld [%g0+0x39c], %g1
.Ltrack_points_store_lifetime:
    ba .Ltrack_points_added
     st %g1, [%o5+TRACKS+4]
.Ltrack_points_search:
    cmp %l3, 0x13
    ble .Ltrack_points_find
     sll %l3, 3, %o5
.Ltrack_points_added:
    add %l5, 1, %l5
.Ltrack_points_next_input:
    ld [%g0+POINT_COUNT], %g1
    cmp %l5, %g1
    bcs .Ltrack_points_input
     sll %l5, 2, %o4
.Ltrack_points_done:
    ret
     restore
.size track_points, .-track_points

! Compact the active list first. A pending request may pulse the line
! three times, then restart scan state in mode 21.
.org 0x4e48
service_request:
    save %sp, -0x68, %sp
    call compact_points
     nop
    ld [%g0+FLAGS], %o5
    srl %o5, 0x10, %g1
    andcc %g1, 1, %g0
    bne .Lservice_request_done
     srl %o5, 0xc, %g1
    andcc %g1, 1, %g0
    bne .Lservice_request_done
     nop
    ldub [%g0+0x54d], %g1
    cmp %g1, 0
    be .Lservice_request_done
     sethi %hi(CONTROL), %g1
    st %g0, [%g1]
    mov 2, %l0
.Lservice_request_pulse:
    call drive_line
     mov 1, %o0
    sethi %hi(0x26400), %o0
    call delay_ticks
     or %o0, 0x33c, %o0
    addcc %l0, -1, %l0
    bpos .Lservice_request_pulse
     nop
    call drive_line
     mov 0, %o0
    lduh [%g0+REQUEST], %g1
    andcc %g1, 1, %g0
    bne,a .Lservice_request_restart
     st %g0, [%g0+VALID]
.Lservice_request_restart:
    call reset_scan_state
     mov 0x15, %o0
    mov 1, %g1
    st %g1, [%g0+0x584]
.Lservice_request_done:
    ret
     restore
.size service_request, .-service_request

! Rearm expired scan counters independently. Defer when the flagged
! mode has at most one hold frame left.
.org 0x4edc
arm_scans:
    ld [%g0+PENDING], %g1
    cmp %g1, 0
    bne,a .Larm_scans_backup
     ld [%g0+BACKUP_DELAY], %g1
    ld [%g0+PERIOD], %g1
    st %g1, [%g0+PENDING]
    st %g0, [%g0+SAMPLES]
    ld [%g0+BACKUP_DELAY], %g1
.Larm_scans_backup:
    cmp %g1, 0
    bne,a .Larm_scans_mode
     lduh [%g0+FLAGS], %g1
    ld [%g0+PERIOD], %g1
    st %g1, [%g0+BACKUP_DELAY]
    st %g0, [%g0+BACKUP_COUNT]
    lduh [%g0+FLAGS], %g1
.Larm_scans_mode:
    andcc %g1, 1, %g0
    be .Larm_scans_done
     nop
    ld [%g0+HOLD_LEFT], %g1
    cmp %g1, 1
    bgu .Larm_scans_done
     mov 1, %g1
    st %g1, [%g0+DEFER]
.Larm_scans_done:
    retl
     nop
.size arm_scans, .-arm_scans

! Publish the packed contact words first, then commit their report header.
.org 0x4f40
publish_points:
    ld [%g0+FLAGS], %g1
    srl %g1, 0xe, %g1
    andcc %g1, 1, %g0
    bne .Lpublish_points_done
     mov 0, %o4
    ld [%g0+POINT_COUNT], %g1
    cmp %o4, %g1
    bcc .Lpublish_points_header
     sethi %hi(CONTROL), %g1
    or %g1, 4, %o3
    sll %o4, 2, %g1
.Lpublish_points_point:
    ld [%g1+POINTS], %o5
    st %o5, [%g1+%o3]
    add %o4, 1, %o4
    ld [%g0+POINT_COUNT], %g1
    cmp %o4, %g1
    bcs .Lpublish_points_point
     sll %o4, 2, %g1
.Lpublish_points_header:
    ld [%g0+REQUEST], %o5
    andcc %o5, 1, %g0
    bne,a .Lpublish_points_mode
     ldub [%g0+0x54e], %g1
    ld [%g0+POINT_COUNT], %g1
    or %o5, 1, %o5
    or %g1, 0x100, %g1
    st %o5, [%g0+REQUEST]
    st %g1, [%g0+POINT_COUNT]
    ldub [%g0+0x54e], %g1
.Lpublish_points_mode:
    cmp %g1, 0
    bne,a .Lpublish_points_count
     ldub [%g0+0x517], %g1
    ld [%g0+OPTIONS], %g1
    srl %g1, 0x16, %g1
    andcc %g1, 1, %g0
    be,a .Lpublish_points_count
     ldub [%g0+0x517], %g1
    ld [%g0+POINT_COUNT], %g1
    or %g1, 0x200, %g1
    st %g1, [%g0+POINT_COUNT]
    ldub [%g0+0x517], %g1
.Lpublish_points_count:
    cmp %g1, 0
    be,a .Lpublish_points_timestamp
     ld [%g0+POINT_COUNT], %o5
    ld [%g0+FLAGS], %g1
    andcc %g1, 0x800, %g0
    be,a .Lpublish_points_options
     ld [%g0+OPTIONS], %o4
    ld [%g0+POINT_COUNT], %g1
    or %g1, 0x400, %g1
    st %g1, [%g0+POINT_COUNT]
    ld [%g0+OPTIONS], %o4
.Lpublish_points_options:
    cmp %o4, 0
    bge .Lpublish_points_sequence
     srl %o4, 0xc, %g1
    ld [%g0+POINT_COUNT], %g1
    sethi %hi(0x1000), %o5
    or %g1, %o5, %g1
    st %g1, [%g0+POINT_COUNT]
    srl %o4, 0xc, %g1
.Lpublish_points_sequence:
    andcc %g1, 1, %g0
    be,a .Lpublish_points_timestamp
     ld [%g0+POINT_COUNT], %o5
! Sequence mode embeds the frame counter and marks bit 15.
    ld [%g0+FRAME_NUMBER], %g1
    sethi %hi(0x59008000), %o5
    sll %g1, 0x10, %g1
    add %g1, %o5, %g1
    ld [%g0+POINT_COUNT], %o5
    or %o5, %g1, %o5
    st %o5, [%g0+POINT_COUNT]
    ld [%g0+POINT_COUNT], %o5
! Only ordinary reports can receive the phase in the upper half.
.Lpublish_points_timestamp:
    sethi %hi(0x8000), %g1
    andcc %o5, %g1, %g0
    bne .Lpublish_points_ready
     st %g0, [%g0+FRAME_NUMBER]
    ldub [%g0+0x517], %g1
    cmp %g1, 0
    bne,a .Lpublish_points_phase
     ld [%g0+PHASE], %g1
    ld [%g0+SIGNAL_LEFT], %g1
    cmp %g1, 0
    be,a .Lpublish_points_publish
     ldub [%g0+0x517], %o4
    ld [%g0+PHASE], %g1
.Lpublish_points_phase:
    sll %g1, 0x10, %g1
    or %o5, %g1, %g1
    st %g1, [%g0+POINT_COUNT]
.Lpublish_points_ready:
    ldub [%g0+0x517], %o4
.Lpublish_points_publish:
    ld [%g0+POINT_COUNT], %o5
    sethi %hi(CONTROL), %g1
    st %o5, [%g1]
    st %o4, [%g0+LAST_COUNT]
.Lpublish_points_done:
    retl
     nop
.size publish_points, .-publish_points

! Choose the output hold time and signal the frame. Copy status bit 2
! into bit 3 for edge detection on the next invocation.
.org 0x50b4
signal_frame:
    save %sp, -0x68, %sp
    ld [%g0+FLAGS], %o4
    srl %o4, 0xe, %g1
    andcc %g1, 1, %g0
    be,a .Lsignal_frame_check
     lduh [%g0+0x516], %g1
    sethi %hi(0x4000), %g1
    andn %o4, %g1, %g1
    ba .Lsignal_frame_remember
     st %g1, [%g0+FLAGS]
.Lsignal_frame_check:
    cmp %g1, 0
    be .Lsignal_frame_edge
     srl %o4, 3, %o5
    andcc %o4, 4, %g0
    be,a .Lsignal_frame_reload
     ld [%g0+PULSE_ENABLE], %g1
    ld [%g0+0x160], %g1
    andcc %g1, 0x400, %g0
    bne,a .Lsignal_frame_reload
     ld [%g0+PULSE_ENABLE], %g1
    srl %o4, 3, %o5
.Lsignal_frame_edge:
    srl %o4, 2, %g1
    and %g1, 1, %g1
    and %o5, 1, %o5
    cmp %g1, %o5
    be,a .Lsignal_frame_hold
     ld [%g0+SIGNAL_LEFT], %g1
    ld [%g0+PULSE_ENABLE], %g1
.Lsignal_frame_reload:
    cmp %g1, 0
    be,a .Lsignal_frame_store
     ldub [%g0+0x360], %g1
    mov 5, %g1
.Lsignal_frame_store:
    st %g1, [%g0+SIGNAL_LEFT]
    ba .Lsignal_frame_signal
     mov 1, %o0
.Lsignal_frame_hold:
    cmp %g1, 0
    be .Lsignal_frame_signal
     mov 0, %o0
    ba .Lsignal_frame_store
     add %g1, -1, %g1
.Lsignal_frame_signal:
    call drive_line
     nop
.Lsignal_frame_remember:
    ld [%g0+FLAGS], %g1
    add %g1, %g1, %o5
    and %o5, 8, %o5
    and %g1, -9, %g1
    or %g1, %o5, %g1
    st %g1, [%g0+FLAGS]
    ret
     restore
.size signal_frame, .-signal_frame

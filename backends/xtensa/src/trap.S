/* openarch.trap — where the processor goes, and how a function gets to run there.
 *
 * Exceptions and interrupts of level 1 come to one pair of vectors, with the
 * place in EPC1 and the state in PS, whose EXCM the processor has set. Each
 * level above has a vector and registers of its own. They are made alike here,
 * so that whatever was interrupted is left the same way, by `rfe', and a trap
 * of one level may go on with a context that one of another level left.
 *
 * A function runs at level 3, with EXCM off: nothing that may run a function
 * interrupts it, and an exception in it is a trap as any other.
 *
 * The frame lies on the stack of what was interrupted. It has what a function
 * may change: a0, a2-a11, SAR, the three registers of the zero-overhead loops,
 * and SCOMPARE1, which the processor's compare and exchange takes its expected
 * value from: an interrupt between the two instructions of one would let it
 * compare with another's. Not in it, as with every context here: the
 * floating-point registers, the booleans they set, the accumulator of MAC16.
 */
    .set    A0, 0
    .set    A2, 4
    .set    A3, 8
    .set    A4, 12
    .set    A5, 16
    .set    A6, 20
    .set    A7, 24
    .set    A8, 28
    .set    A9, 32
    .set    A10, 36
    .set    A11, 40
    .set    SAR_, 44
    .set    PS_, 48
    .set    LBEG_, 52
    .set    LEND_, 56
    .set    LCOUNT_, 60
    .set    SCOMPARE1_, 64
    .set    TRAP, 72                    /* an arch_trap_frame, whose first word is the place */
    .set    FRAME, 112

/* The table the processor looks into by the distance from VECBASE. Its first
 * part is for register windows, of which there are none: the entry lies there.
 * A board's script places `.vectors' first, where no gap is before it. */
    .section .vectors,"ax",@progbits
    .globl  openarch_xtensa_vectors
    .align  1024
openarch_xtensa_vectors:

/* One for each way in: a0 in a register of the level, the place, the state, the cause. */
    .macro  enters level, place
    .align  4
enters_\level:
    addi    a1, a1, -FRAME
    s32i    a2, a1, A2
    s32i    a3, a1, A3
    s32i    a4, a1, A4
    s32i    a5, a1, A5
    rsr     a2, excsave\level
    rsr     a3, \place
    .endm

    enters  1, epc1
    rsr.exccause a5
    rsr.ps  a4
    j       saves

    .macro  enters_above level, cause
    enters  \level, epc\level
    rsr     a4, eps\level
    movi    a5, \cause
    j       saves
    .endm
    enters_above 2, 4                   /* as an interrupt of level 1 has it */
    enters_above 3, 4
    enters_above 6, 64                  /* of none of the processor's: a breakpoint */

    .align  4
    .globl  arch_trap_entry
    .type   arch_trap_entry, @function
arch_trap_entry:
saves:
    s32i    a2, a1, A0
    s32i    a3, a1, TRAP
    movi    a2, 0x10                    /* as it is left, EXCM is on until `rfe' */
    or      a4, a4, a2
    s32i    a4, a1, PS_
    s32i    a6, a1, A6
    s32i    a7, a1, A7
    s32i    a8, a1, A8
    s32i    a9, a1, A9
    s32i    a10, a1, A10
    s32i    a11, a1, A11
    rsr.sar a6
    rsr.lbeg a7
    rsr.lend a8
    rsr.lcount a9
    rsr.scompare1 a10
    s32i    a6, a1, SAR_
    s32i    a7, a1, LBEG_
    s32i    a8, a1, LEND_
    s32i    a9, a1, LCOUNT_
    s32i    a10, a1, SCOMPARE1_
    movi    a2, 0x23
    wsr.ps  a2
    rsync
    addi    a2, a1, TRAP
    mov     a3, a5
    call0   arch_trap_dispatch

    l32i    a2, a1, PS_
    wsr.ps  a2
    rsync
    l32i    a3, a1, TRAP
    l32i    a6, a1, SAR_
    l32i    a7, a1, LBEG_
    l32i    a8, a1, LEND_
    l32i    a9, a1, LCOUNT_
    l32i    a10, a1, SCOMPARE1_
    wsr.epc1 a3
    wsr.sar a6
    wsr.lbeg a7
    wsr.lend a8
    wsr.lcount a9
    wsr.scompare1 a10
    isync
    l32i    a0, a1, A0
    l32i    a2, a1, A2
    l32i    a3, a1, A3
    l32i    a4, a1, A4
    l32i    a5, a1, A5
    l32i    a6, a1, A6
    l32i    a7, a1, A7
    l32i    a8, a1, A8
    l32i    a9, a1, A9
    l32i    a10, a1, A10
    l32i    a11, a1, A11
    addi    a1, a1, FRAME
    rfe
    .size   arch_trap_entry, . - arch_trap_entry

/* openarch.context. It lies here, where the table has room.
 *
 * A called function keeps a1 (the stack) and a12-a15, and returns by a0: six
 * words. SAR, the registers of the zero-overhead loops and SCOMPARE1 are of
 * those a call may change, so a switch at a call saves none of them; a trap
 * does.
 */
    .globl  arch_context_switch
    .type   arch_context_switch, @function
    .align  4
arch_context_switch:                    /* a2 = from, a3 = to */
    s32i    a0,  a2, 0
    s32i    a1,  a2, 4
    s32i    a12, a2, 8
    s32i    a13, a2, 12
    s32i    a14, a2, 16
    s32i    a15, a2, 20
    l32i    a0,  a3, 0
    l32i    a1,  a3, 4
    l32i    a12, a3, 8
    l32i    a13, a3, 12
    l32i    a14, a3, 16
    l32i    a15, a3, 20
    ret
    .size   arch_context_switch, . - arch_context_switch

/* Where a context begins that has never run: a12 has its function, a13 that
 * function's argument, which the switch brings as it does of every context. */
    .globl  arch_context_entry
    .type   arch_context_entry, @function
    .align  4
arch_context_entry:
    mov     a2, a13
    movi    a0, 0
    jx      a12
    .size   arch_context_entry, . - arch_context_entry

/* Of the levels a function cannot run at, and of an exception within the entry
 * above (a stack that is not there), there is nobody to tell: it stays. */
    .org    openarch_xtensa_vectors + 0x180
    wsr.excsave2 a0
    j       enters_2
    .org    openarch_xtensa_vectors + 0x1c0
    wsr.excsave3 a0
    j       enters_3
    .org    openarch_xtensa_vectors + 0x200
    j       .
    .org    openarch_xtensa_vectors + 0x240
    j       .
    .org    openarch_xtensa_vectors + 0x280
    wsr.excsave6 a0
    j       enters_6
    .org    openarch_xtensa_vectors + 0x2c0
    j       .
    .org    openarch_xtensa_vectors + 0x300
    wsr.excsave1 a0
    j       enters_1
    .org    openarch_xtensa_vectors + 0x340
    wsr.excsave1 a0
    j       enters_1
    .org    openarch_xtensa_vectors + 0x3c0
    j       .

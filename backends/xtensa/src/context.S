/* openarch.context — the Xtensa backend, `call0` convention.
 *
 * A called function keeps a1 (the stack) and a12-a15, and returns by a0: six
 * words. SAR, the registers of the zero-overhead loops and SCOMPARE1 are of
 * those a call may change, so a switch at a call saves none of them; a trap
 * does (trap.S).
 */
    .section .text.arch_context_switch,"ax",@progbits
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
    .section .text.arch_context_entry,"ax",@progbits
    .globl  arch_context_entry
    .type   arch_context_entry, @function
    .align  4
arch_context_entry:
    mov     a2, a13
    movi    a0, 0
    jx      a12
    .size   arch_context_entry, . - arch_context_entry

/* Into a program without rights, and out of it again.
 *
 * `arch_user_enter(state)` keeps what the C convention wants kept on the stack
 * it was called on, the state's address above it, and returns to the program by
 * `eret`. That stack is SP_EL1 meanwhile, so any trap of the program finds it;
 * the vector's slots 8 to 11 (trap.S) come here, and `arch_user_enter` returns.
 *
 * The state is `Registers` in user_impl.cpp: x0 to x30, then what is below.
 */
    .set SP_,    31*8
    .set PC,     32*8
    .set PSTATE, 33*8
    .set SLOT,   34*8
    .set ESR,    35*8
    .set FAR,    36*8
    .set FPSR,   37*8
    .set FPCR,   38*8
    .set FLOAT,  40*8
    .set KEPT,   176

    .section .text.arch_user,"ax",@progbits
    .globl  arch_user_enter
    .type   arch_user_enter, @function
    .balign 4
arch_user_enter:
    stp     x29, x30, [sp, #-KEPT]!
    stp     x19, x20, [sp, #16]
    stp     x21, x22, [sp, #32]
    stp     x23, x24, [sp, #48]
    stp     x25, x26, [sp, #64]
    stp     x27, x28, [sp, #80]
    stp     d8, d9, [sp, #96]
    stp     d10, d11, [sp, #112]
    stp     d12, d13, [sp, #128]
    stp     d14, d15, [sp, #144]
    str     x0, [sp, #160]
    ldp     x1, x2, [x0, #PC]
    msr     elr_el1, x1
    msr     spsr_el1, x2
    ldr     x1, [x0, #SP_]
    msr     sp_el0, x1
    ldp     x1, x2, [x0, #FPSR]
    msr     fpsr, x1
    msr     fpcr, x2
    add     x1, x0, #FLOAT
    ldp     q0, q1, [x1, #0]
    ldp     q2, q3, [x1, #32]
    ldp     q4, q5, [x1, #64]
    ldp     q6, q7, [x1, #96]
    ldp     q8, q9, [x1, #128]
    ldp     q10, q11, [x1, #160]
    ldp     q12, q13, [x1, #192]
    ldp     q14, q15, [x1, #224]
    ldp     q16, q17, [x1, #256]
    ldp     q18, q19, [x1, #288]
    ldp     q20, q21, [x1, #320]
    ldp     q22, q23, [x1, #352]
    ldp     q24, q25, [x1, #384]
    ldp     q26, q27, [x1, #416]
    ldp     q28, q29, [x1, #448]
    ldp     q30, q31, [x1, #480]
    ldp     x2, x3, [x0, #16]
    ldp     x4, x5, [x0, #32]
    ldp     x6, x7, [x0, #48]
    ldp     x8, x9, [x0, #64]
    ldp     x10, x11, [x0, #80]
    ldp     x12, x13, [x0, #96]
    ldp     x14, x15, [x0, #112]
    ldp     x16, x17, [x0, #128]
    ldp     x18, x19, [x0, #144]
    ldp     x20, x21, [x0, #160]
    ldp     x22, x23, [x0, #176]
    ldp     x24, x25, [x0, #192]
    ldp     x26, x27, [x0, #208]
    ldp     x28, x29, [x0, #224]
    ldr     x30, [x0, #30*8]
    ldp     x0, x1, [x0]
    eret
    .size   arch_user_enter, . - arch_user_enter

/* Jumped to with the slot in x1, and the program's x0 and x1 on the stack. */
    .globl  arch_user_trapped
    .type   arch_user_trapped, @function
    .balign 4
arch_user_trapped:
    ldr     x0, [sp, #16 + 160]
    stp     x2, x3, [x0, #16]
    stp     x4, x5, [x0, #32]
    stp     x6, x7, [x0, #48]
    stp     x8, x9, [x0, #64]
    stp     x10, x11, [x0, #80]
    stp     x12, x13, [x0, #96]
    stp     x14, x15, [x0, #112]
    stp     x16, x17, [x0, #128]
    stp     x18, x19, [x0, #144]
    stp     x20, x21, [x0, #160]
    stp     x22, x23, [x0, #176]
    stp     x24, x25, [x0, #192]
    stp     x26, x27, [x0, #208]
    stp     x28, x29, [x0, #224]
    str     x30, [x0, #30*8]
    str     x1, [x0, #SLOT]
    ldp     x1, x2, [sp], #16
    stp     x1, x2, [x0]
    mrs     x1, sp_el0
    str     x1, [x0, #SP_]
    mrs     x1, elr_el1
    mrs     x2, spsr_el1
    stp     x1, x2, [x0, #PC]
    mrs     x1, esr_el1
    mrs     x2, far_el1
    stp     x1, x2, [x0, #ESR]
    mrs     x1, fpsr
    mrs     x2, fpcr
    stp     x1, x2, [x0, #FPSR]
    msr     fpsr, xzr               /* the kernel rounds as it always does */
    msr     fpcr, xzr
    add     x1, x0, #FLOAT
    stp     q0, q1, [x1, #0]
    stp     q2, q3, [x1, #32]
    stp     q4, q5, [x1, #64]
    stp     q6, q7, [x1, #96]
    stp     q8, q9, [x1, #128]
    stp     q10, q11, [x1, #160]
    stp     q12, q13, [x1, #192]
    stp     q14, q15, [x1, #224]
    stp     q16, q17, [x1, #256]
    stp     q18, q19, [x1, #288]
    stp     q20, q21, [x1, #320]
    stp     q22, q23, [x1, #352]
    stp     q24, q25, [x1, #384]
    stp     q26, q27, [x1, #416]
    stp     q28, q29, [x1, #448]
    stp     q30, q31, [x1, #480]
    ldp     x19, x20, [sp, #16]
    ldp     x21, x22, [sp, #32]
    ldp     x23, x24, [sp, #48]
    ldp     x25, x26, [sp, #64]
    ldp     x27, x28, [sp, #80]
    ldp     d8, d9, [sp, #96]
    ldp     d10, d11, [sp, #112]
    ldp     d12, d13, [sp, #128]
    ldp     d14, d15, [sp, #144]
    ldp     x29, x30, [sp], #KEPT
    ret
    .size   arch_user_trapped, . - arch_user_trapped

    .section .note.GNU-stack,"",@progbits

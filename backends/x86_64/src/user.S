/* Into a program without rights, and out of it again.
 *
 * `arch_user_enter(state, stack)` keeps what the C convention wants kept on the
 * stack it was called on, writes that stack's address to `*stack` (the task
 * state's, where the processor looks for one when a program traps) and returns
 * to the program by `iretq`. Any trap of the program arrives on that stack by
 * the same stubs as the kernel's own (trap.S), which send it here: then
 * `arch_user_enter` returns.
 *
 * The state is `Registers` in user_impl.cpp: fifteen registers in the order
 * below, then rip, cs, rflags, rsp, ss, vector, error, and at 512 what
 * `fxsave64` writes.
 */
    .set RIP,    15*8
    .set CS,     16*8
    .set RFLAGS, 17*8
    .set RSP,    18*8
    .set SS,     19*8
    .set VECTOR, 20*8
    .set ERROR,  21*8
    .set FLOAT,  512

    .section .text.arch_user,"ax",@progbits
    .globl  arch_user_enter
    .type   arch_user_enter, @function
    .balign 16
arch_user_enter:
    pushq   %rbx
    pushq   %rbp
    pushq   %r12
    pushq   %r13
    pushq   %r14
    pushq   %r15
    subq    $16, %rsp
    stmxcsr (%rsp)
    fnstcw  4(%rsp)
    pushq   %rdi                    /* the state: 16-byte aligned here */
    movq    %rsp, (%rsi)
    fxrstor64 FLOAT(%rdi)
    pushq   SS(%rdi)
    pushq   RSP(%rdi)
    pushq   RFLAGS(%rdi)
    pushq   CS(%rdi)
    pushq   RIP(%rdi)
    movq     0*8(%rdi), %rax
    movq     1*8(%rdi), %rbx
    movq     2*8(%rdi), %rcx
    movq     3*8(%rdi), %rdx
    movq     4*8(%rdi), %rsi
    movq     6*8(%rdi), %rbp
    movq     7*8(%rdi), %r8
    movq     8*8(%rdi), %r9
    movq     9*8(%rdi), %r10
    movq    10*8(%rdi), %r11
    movq    11*8(%rdi), %r12
    movq    12*8(%rdi), %r13
    movq    13*8(%rdi), %r14
    movq    14*8(%rdi), %r15
    movq     5*8(%rdi), %rdi
    iretq
    .size   arch_user_enter, . - arch_user_enter

/* Jumped to with the vector, the error code and the processor's five words on
 * the stack, and the state's address behind them. */
    .globl  arch_user_trapped
    .type   arch_user_trapped, @function
    .balign 16
arch_user_trapped:
    pushq   %rdi
    movq    8*8(%rsp), %rdi
    movq    %rax,  0*8(%rdi)
    movq    %rbx,  1*8(%rdi)
    movq    %rcx,  2*8(%rdi)
    movq    %rdx,  3*8(%rdi)
    movq    %rsi,  4*8(%rdi)
    movq    %rbp,  6*8(%rdi)
    movq    %r8,   7*8(%rdi)
    movq    %r9,   8*8(%rdi)
    movq    %r10,  9*8(%rdi)
    movq    %r11, 10*8(%rdi)
    movq    %r12, 11*8(%rdi)
    movq    %r13, 12*8(%rdi)
    movq    %r14, 13*8(%rdi)
    movq    %r15, 14*8(%rdi)
    popq    5*8(%rdi)
    popq    VECTOR(%rdi)
    popq    ERROR(%rdi)
    popq    RIP(%rdi)
    popq    CS(%rdi)
    popq    RFLAGS(%rdi)
    popq    RSP(%rdi)
    popq    SS(%rdi)
    fxsave64 FLOAT(%rdi)
    cld
    addq    $8, %rsp                /* the state */
    fldcw   4(%rsp)
    ldmxcsr (%rsp)
    addq    $16, %rsp
    popq    %r15
    popq    %r14
    popq    %r13
    popq    %r12
    popq    %rbp
    popq    %rbx
    ret
    .size   arch_user_trapped, . - arch_user_trapped

    .section .note.GNU-stack,"",@progbits

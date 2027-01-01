/* Into a program without rights, and out of it again.
 *
 * `arch_user_enter(state)` keeps what the C convention wants kept on the stack
 * it was called on, and the state's address, and returns to the program by
 * `mret`. Until it is back, traps come here and not to the kernel's own entry
 * (trap.S), and `mscratch` holds that stack: what both had is kept as well.
 *
 * The state is `Registers` in user_impl.cpp: the address it goes on at, x1 to
 * x31, and from FLOAT on f0 to f31.
 */
    .set FLOAT,  256
    .set FCSR,   512
    .set CAUSE,  520
    .set VALUE,  528
    .set STATE,  216
    .set SCRATCH,224
    .set VECTOR, 232
    .set T0,     240
    .set KEPT,   256

    .option push
    .option arch, +d
    .section .text.arch_user,"ax",@progbits
    .globl  arch_user_enter
    .type   arch_user_enter, @function
    .balign 4
arch_user_enter:
    addi    sp, sp, -KEPT
    sd      ra, 0(sp)
    sd      s0, 8(sp)
    sd      s1, 16(sp)
    sd      s2, 24(sp)
    sd      s3, 32(sp)
    sd      s4, 40(sp)
    sd      s5, 48(sp)
    sd      s6, 56(sp)
    sd      s7, 64(sp)
    sd      s8, 72(sp)
    sd      s9, 80(sp)
    sd      s10, 88(sp)
    sd      s11, 96(sp)
    sd      gp, 104(sp)
    sd      tp, 112(sp)
    fsd     fs0, 120(sp)
    fsd     fs1, 128(sp)
    fsd     fs2, 136(sp)
    fsd     fs3, 144(sp)
    fsd     fs4, 152(sp)
    fsd     fs5, 160(sp)
    fsd     fs6, 168(sp)
    fsd     fs7, 176(sp)
    fsd     fs8, 184(sp)
    fsd     fs9, 192(sp)
    fsd     fs10, 200(sp)
    fsd     fs11, 208(sp)
    sd      a0, STATE(sp)
    csrr    t0, mscratch
    sd      t0, SCRATCH(sp)
    la      t0, arch_user_trap
    csrrw   t0, mtvec, t0
    sd      t0, VECTOR(sp)
    csrw    mscratch, sp
    ld      t0, 0(a0)
    csrw    mepc, t0
    ld      t0, FCSR(a0)
    fscsr   t0
    fld     f0, FLOAT + 0(a0)
    fld     f1, FLOAT + 8(a0)
    fld     f2, FLOAT + 16(a0)
    fld     f3, FLOAT + 24(a0)
    fld     f4, FLOAT + 32(a0)
    fld     f5, FLOAT + 40(a0)
    fld     f6, FLOAT + 48(a0)
    fld     f7, FLOAT + 56(a0)
    fld     f8, FLOAT + 64(a0)
    fld     f9, FLOAT + 72(a0)
    fld     f10, FLOAT + 80(a0)
    fld     f11, FLOAT + 88(a0)
    fld     f12, FLOAT + 96(a0)
    fld     f13, FLOAT + 104(a0)
    fld     f14, FLOAT + 112(a0)
    fld     f15, FLOAT + 120(a0)
    fld     f16, FLOAT + 128(a0)
    fld     f17, FLOAT + 136(a0)
    fld     f18, FLOAT + 144(a0)
    fld     f19, FLOAT + 152(a0)
    fld     f20, FLOAT + 160(a0)
    fld     f21, FLOAT + 168(a0)
    fld     f22, FLOAT + 176(a0)
    fld     f23, FLOAT + 184(a0)
    fld     f24, FLOAT + 192(a0)
    fld     f25, FLOAT + 200(a0)
    fld     f26, FLOAT + 208(a0)
    fld     f27, FLOAT + 216(a0)
    fld     f28, FLOAT + 224(a0)
    fld     f29, FLOAT + 232(a0)
    fld     f30, FLOAT + 240(a0)
    fld     f31, FLOAT + 248(a0)
    ld      x1, 8(a0)
    ld      x2, 16(a0)
    ld      x3, 24(a0)
    ld      x4, 32(a0)
    ld      x5, 40(a0)
    ld      x6, 48(a0)
    ld      x7, 56(a0)
    ld      x8, 64(a0)
    ld      x9, 72(a0)
    ld      x11, 88(a0)
    ld      x12, 96(a0)
    ld      x13, 104(a0)
    ld      x14, 112(a0)
    ld      x15, 120(a0)
    ld      x16, 128(a0)
    ld      x17, 136(a0)
    ld      x18, 144(a0)
    ld      x19, 152(a0)
    ld      x20, 160(a0)
    ld      x21, 168(a0)
    ld      x22, 176(a0)
    ld      x23, 184(a0)
    ld      x24, 192(a0)
    ld      x25, 200(a0)
    ld      x26, 208(a0)
    ld      x27, 216(a0)
    ld      x28, 224(a0)
    ld      x29, 232(a0)
    ld      x30, 240(a0)
    ld      x31, 248(a0)
    ld      x10, 80(x10)
    mret
    .size   arch_user_enter, . - arch_user_enter

    .type   arch_user_trap, @function
    .balign 4
arch_user_trap:
    csrrw   sp, mscratch, sp
    sd      t0, T0(sp)
    ld      t0, STATE(sp)
    sd      x1, 8(t0)
    sd      x3, 24(t0)
    sd      x4, 32(t0)
    sd      x6, 48(t0)
    sd      x7, 56(t0)
    sd      x8, 64(t0)
    sd      x9, 72(t0)
    sd      x10, 80(t0)
    sd      x11, 88(t0)
    sd      x12, 96(t0)
    sd      x13, 104(t0)
    sd      x14, 112(t0)
    sd      x15, 120(t0)
    sd      x16, 128(t0)
    sd      x17, 136(t0)
    sd      x18, 144(t0)
    sd      x19, 152(t0)
    sd      x20, 160(t0)
    sd      x21, 168(t0)
    sd      x22, 176(t0)
    sd      x23, 184(t0)
    sd      x24, 192(t0)
    sd      x25, 200(t0)
    sd      x26, 208(t0)
    sd      x27, 216(t0)
    sd      x28, 224(t0)
    sd      x29, 232(t0)
    sd      x30, 240(t0)
    sd      x31, 248(t0)
    ld      t1, T0(sp)
    sd      t1, 5*8(t0)
    csrr    t1, mscratch
    sd      t1, 2*8(t0)
    csrr    t1, mepc
    sd      t1, 0(t0)
    csrr    t1, mcause
    sd      t1, CAUSE(t0)
    csrr    t1, mtval
    sd      t1, VALUE(t0)
    frcsr   t1
    sd      t1, FCSR(t0)
    fscsr   x0                      /* the kernel rounds as it always does */
    fsd     f0, FLOAT + 0(t0)
    fsd     f1, FLOAT + 8(t0)
    fsd     f2, FLOAT + 16(t0)
    fsd     f3, FLOAT + 24(t0)
    fsd     f4, FLOAT + 32(t0)
    fsd     f5, FLOAT + 40(t0)
    fsd     f6, FLOAT + 48(t0)
    fsd     f7, FLOAT + 56(t0)
    fsd     f8, FLOAT + 64(t0)
    fsd     f9, FLOAT + 72(t0)
    fsd     f10, FLOAT + 80(t0)
    fsd     f11, FLOAT + 88(t0)
    fsd     f12, FLOAT + 96(t0)
    fsd     f13, FLOAT + 104(t0)
    fsd     f14, FLOAT + 112(t0)
    fsd     f15, FLOAT + 120(t0)
    fsd     f16, FLOAT + 128(t0)
    fsd     f17, FLOAT + 136(t0)
    fsd     f18, FLOAT + 144(t0)
    fsd     f19, FLOAT + 152(t0)
    fsd     f20, FLOAT + 160(t0)
    fsd     f21, FLOAT + 168(t0)
    fsd     f22, FLOAT + 176(t0)
    fsd     f23, FLOAT + 184(t0)
    fsd     f24, FLOAT + 192(t0)
    fsd     f25, FLOAT + 200(t0)
    fsd     f26, FLOAT + 208(t0)
    fsd     f27, FLOAT + 216(t0)
    fsd     f28, FLOAT + 224(t0)
    fsd     f29, FLOAT + 232(t0)
    fsd     f30, FLOAT + 240(t0)
    fsd     f31, FLOAT + 248(t0)
    ld      t1, SCRATCH(sp)
    csrw    mscratch, t1
    ld      t1, VECTOR(sp)
    csrw    mtvec, t1
    ld      ra, 0(sp)
    ld      s0, 8(sp)
    ld      s1, 16(sp)
    ld      s2, 24(sp)
    ld      s3, 32(sp)
    ld      s4, 40(sp)
    ld      s5, 48(sp)
    ld      s6, 56(sp)
    ld      s7, 64(sp)
    ld      s8, 72(sp)
    ld      s9, 80(sp)
    ld      s10, 88(sp)
    ld      s11, 96(sp)
    ld      gp, 104(sp)
    ld      tp, 112(sp)
    fld     fs0, 120(sp)
    fld     fs1, 128(sp)
    fld     fs2, 136(sp)
    fld     fs3, 144(sp)
    fld     fs4, 152(sp)
    fld     fs5, 160(sp)
    fld     fs6, 168(sp)
    fld     fs7, 176(sp)
    fld     fs8, 184(sp)
    fld     fs9, 192(sp)
    fld     fs10, 200(sp)
    fld     fs11, 208(sp)
    addi    sp, sp, KEPT
    ret
    .size   arch_user_trap, . - arch_user_trap
    .option pop

    .section .note.GNU-stack,"",@progbits

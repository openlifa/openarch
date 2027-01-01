#include "machine.h"

namespace {
volatile arch_u32& word(arch_u64 at) { return *reinterpret_cast<volatile arch_u32*>(at); }
constexpr arch_u64 kSerial = 0x09000000, kDistributor = 0x08000000, kInterface = 0x08010000;
constexpr arch_u32 kTimer = 30;
}  // namespace

const arch_u64 machine::begin = 0x40000000;
const arch_u64 machine::devices[] = {kSerial, kDistributor, kInterface, 0};

void machine::interrupt_soon() {
    word(kDistributor) = 1;
    word(kDistributor + 0x100) = 1u << kTimer;
    word(kInterface + 4) = 0xFF;
    word(kInterface) = 1;
    asm volatile("msr cntp_tval_el0, %0\n\tmsr cntp_ctl_el0, %1\n\tisb" :: "r"(100'000ull), "r"(1ull));
}
void machine::interrupt_taken() {
    const arch_u32 which = word(kInterface + 0xC);
    asm volatile("msr cntp_ctl_el0, %0\n\tisb" :: "r"(0ull));
    word(kInterface + 0x10) = which;
}
void machine::spoil_floats() { asm volatile("movi v7.16b, #255\n\tmovi v31.16b, #255" ::: "v7", "v31"); }

asm(R"(
    .section .text.program,"ax",@progbits
    .globl program_keeps
    .balign 4
program_keeps:
    stp     x29, x30, [sp, #-16]!
    fmov    d31, x1
    mov     x9, x0
    mov     x0, x1
    blr     x9
    fmov    x0, d31
    ldp     x29, x30, [sp], #16
    ret
)");

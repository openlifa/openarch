#include "machine.h"

namespace {
volatile arch_u64& timer(unsigned at) { return *reinterpret_cast<volatile arch_u64*>(0x02000000ull + at); }
constexpr unsigned kNow = 0xBFF8, kThen = 0x4000;
}  // namespace

const arch_u64 machine::begin = 0x80000000;
const arch_u64 machine::devices[] = {0};   // machine mode has them at their physical addresses

void machine::interrupt_soon() {
    timer(kThen) = timer(kNow) + 10'000;
    asm volatile("csrs mie, %0" :: "r"(1ul << 7));
}
void machine::interrupt_taken() { timer(kThen) = ~0ull; }
void machine::spoil_floats() {
    asm volatile(".option push\n\t.option arch, +d\n\tfmv.d.x ft11, %0\n\tfmv.d.x fs0, %0\n\t.option pop" :: "r"(-1l));
}

asm(R"(
    .option push
    .option arch, +d
    .section .text.program,"ax",@progbits
    .globl program_keeps
    .balign 4
program_keeps:
    addi    sp, sp, -16
    sd      ra, 0(sp)
    fmv.d.x ft11, a1
    mv      t1, a0
    mv      a0, a1
    jalr    t1
    fmv.x.d a0, ft11
    ld      ra, 0(sp)
    addi    sp, sp, 16
    ret
    .option pop
)");

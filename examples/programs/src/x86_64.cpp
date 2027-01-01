#include "machine.h"

namespace {
volatile arch_u32& controller(unsigned at) { return *reinterpret_cast<volatile arch_u32*>(0xFEE00000ull + at); }
void out(unsigned short port, unsigned char value) { asm volatile("outb %0, %1" :: "a"(value), "Nd"(port)); }
}  // namespace

const arch_u64 machine::begin = 0x100000;
const arch_u64 machine::devices[] = {0xFEE00000, 0};

void machine::interrupt_soon() {
    out(0x21, 0xFF);   // the old controllers say nothing
    out(0xA1, 0xFF);
    controller(0x0F0) = 0x1FF;
    controller(0x3E0) = 3;
    controller(0x320) = 32;
    controller(0x380) = 1'000'000;
}
void machine::interrupt_taken() { controller(0x0B0) = 0; }
void machine::spoil_floats() {
    asm volatile("pcmpeqd %%xmm6, %%xmm6\n\tmovdqa %%xmm6, %%xmm7" ::: "xmm6", "xmm7");
}

asm(R"(
    .section .text.program,"ax",@progbits
    .globl program_keeps
program_keeps:
    subq    $24, %rsp
    movq    %rsi, %xmm7
    movq    %rdi, %rax
    movq    %rsi, %rdi
    xorl    %esi, %esi
    call    *%rax
    movq    %xmm7, %rax
    addq    $24, %rsp
    ret
)");

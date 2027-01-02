// openarch.lines — the riscv64 backend: the bits of `mie'. The machine orders them itself and has no
// levels that could be chosen.
#include <openarch/abi.h>

extern "C" {

int arch_line_enable(arch_u32 line, arch_u32 level) {
    if (line >= 64 || level != 1)
        return 0;
    asm volatile("csrs mie, %0" :: "r"(1ULL << line));
    arch_u64 lines;
    asm volatile("csrr %0, mie" : "=r"(lines));
    return lines >> line & 1;   // a line that is not there stays off
}
void arch_line_disable(arch_u32 line) {
    if (line < 64)
        asm volatile("csrc mie, %0" :: "r"(1ULL << line));
}
arch_u32 arch_line_level(arch_u32 line) { return line < 64; }
arch_u32 arch_line_highest(void) { return 1; }

}

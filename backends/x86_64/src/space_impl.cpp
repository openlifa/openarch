// Address spaces: CR3 and what the processor remembers of them.
#include <openarch/abi.h>

extern "C" int arch_space_levels(void) { return 4; }

extern "C" void arch_space_use(arch_u64 root) {
    asm volatile("movq %0, %%cr3" :: "r"(root) : "memory");
}
extern "C" arch_u64 arch_space_current(void) {
    arch_u64 root;
    asm volatile("movq %%cr3, %0" : "=r"(root));
    return root & 0x000ffffffffff000ULL;
}
extern "C" void arch_space_forget(arch_uptr address) {
    asm volatile("invlpg (%0)" :: "r"(address) : "memory");
}

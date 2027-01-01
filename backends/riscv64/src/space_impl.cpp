// Address spaces: Sv39, three tables deep. They are the programs': machine mode, where this backend's kernel is, has
// physical addresses whatever is used here.
#include <openarch/abi.h>

namespace {
constexpr arch_u64 kSv39 = 8ULL << 60, kTable = (1ULL << 44) - 1;
}  // namespace

extern "C" int arch_space_levels(void) { return 3; }

extern "C" void arch_space_use(arch_u64 root) {
    asm volatile("csrw satp, %0\n\tsfence.vma" :: "r"(kSv39 | root >> 12) : "memory");
}
extern "C" arch_u64 arch_space_current(void) {
    arch_u64 space;
    asm volatile("csrr %0, satp" : "=r"(space));
    return (space & kTable) << 12;
}
extern "C" void arch_space_forget(arch_uptr address) {
    asm volatile("sfence.vma %0" :: "r"(address) : "memory");
}

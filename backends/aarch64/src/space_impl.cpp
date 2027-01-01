// Address spaces: the lower half of the addresses, by TTBR0. The upper half is another register's, and the kernel's.
#include <openarch/abi.h>

namespace {
constexpr arch_u64 kRoot = 0x0000fffffffff000ULL;
constexpr arch_u64 kPaging = 1, kCaches = 1 << 2 | 1 << 12;
}  // namespace

extern "C" int arch_space_levels(void) { return 4; }

extern "C" void arch_space_use(arch_u64 root) {
    arch_u64 control;
    asm volatile("mrs %0, sctlr_el1" : "=r"(control));
    if (!(control & kPaging)) {
        // 48 bits of addresses in pages of 4 KiB, tables read through the caches; no upper half before a kernel has one.
        arch_u64 features;
        asm volatile("mrs %0, id_aa64mmfr0_el1" : "=r"(features));
        constexpr arch_u64 kLower = 16 | 1 << 8 | 1 << 10 | 3 << 12, kNoUpper = 16ULL << 16 | 1ULL << 23 | 2ULL << 30;
        const arch_u64 bits = (features & 15) < 5 ? features & 15 : 5;
        asm volatile("msr tcr_el1, %0" :: "r"(kLower | kNoUpper | bits << 32));
        arch_pte_install_memory_attributes();
    }
    asm volatile("dsb ishst\n\tmsr ttbr0_el1, %0\n\tisb\n\ttlbi vmalle1\n\tdsb nsh\n\tisb" :: "r"(root) : "memory");
    if (!(control & kPaging))
        asm volatile("ic iallu\n\tdsb nsh\n\tisb\n\tmsr sctlr_el1, %0\n\tisb" :: "r"(control | kPaging | kCaches) : "memory");
}
extern "C" arch_u64 arch_space_current(void) {
    arch_u64 root;
    asm volatile("mrs %0, ttbr0_el1" : "=r"(root));
    return root & kRoot;
}
extern "C" void arch_space_forget(arch_uptr address) {
    constexpr arch_u64 kPage = (1ULL << 44) - 1;
    asm volatile("dsb ishst\n\ttlbi vaae1is, %0\n\tdsb ish\n\tisb" :: "r"(address >> 12 & kPage) : "memory");
}

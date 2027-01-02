// openarch.pte — what this machine does not have. A kernel that needs an address space asks for
// `openarch:address-space' and is refused by name as its packages are resolved; one that comes here
// all the same learns it at the first call.
#include <openarch/abi.h>

extern "C" {

// The program's, where it has one.
[[gnu::weak]] void openarch_panic(const char* what);

static void refuse() {
    if (openarch_panic)
        openarch_panic("openarch: this machine has no address space");
    for (;;)
        asm volatile("waiti 3");
}

arch_u64 arch_pte_make_leaf(arch_u64, int, int, int) {
    refuse();
    return 0;
}
int arch_pte_valid(arch_u64) {
    refuse();
    return 0;
}
arch_u64 arch_pte_phys(arch_u64) {
    refuse();
    return 0;
}
void arch_pte_install_memory_attributes(void) {}
arch_u32 arch_pte_entry_bytes(void) {
    return 0;
}

}  // extern "C"

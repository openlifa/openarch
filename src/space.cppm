// mcpplibs.openarch.space: address spaces, by their root tables. The entries of the tables are mcpplibs.openarch.pte's;
// what is mapped where is the kernel's.
module;
#include <openarch/abi.h>

export module mcpplibs.openarch.space;

export namespace arch {

// Tables from the root to a page, each of 512 entries; a page has 4096 bytes.
inline int space_levels() noexcept { return ::arch_space_levels(); }

// The space whose root table lies at this physical address, from here on. What runs has to be in it where it is now.
inline void use_space(arch_u64 root) noexcept { ::arch_space_use(root); }
inline arch_u64 current_space() noexcept { return ::arch_space_current(); }

// An entry for this address was changed in the present space.
inline void forget(arch_uptr address) noexcept { ::arch_space_forget(address); }

}  // namespace arch

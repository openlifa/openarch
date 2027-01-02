// openarch.clock — the processor's cycles, and an interrupt at one of them (`openarch:cycles').
module;
#include <openarch/abi.h>
export module mcpplibs.openarch.clock;

export namespace arch {

inline constexpr arch_u64 no_alarm = ~arch_u64{0};

inline arch_u64 cycles() noexcept { return ::arch_clock_cycles(); }
inline void cycle_alarm(arch_u64 at) noexcept { ::arch_clock_cycle_alarm(at); }
inline arch_u32 cycle_line() noexcept { return ::arch_clock_cycle_line(); }

}  // namespace arch

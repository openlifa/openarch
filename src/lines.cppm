// openarch.lines — the lines by which interrupts reach a processor (`openarch:lines').
module;
#include <openarch/abi.h>
export module mcpplibs.openarch.lines;

export namespace arch {

[[nodiscard]] inline bool enable_line(arch_u32 line, arch_u32 level) noexcept {
    return ::arch_line_enable(line, level) != 0;
}
inline void disable_line(arch_u32 line) noexcept { ::arch_line_disable(line); }
inline arch_u32 level_of(arch_u32 line) noexcept { return ::arch_line_level(line); }
inline arch_u32 highest_level() noexcept { return ::arch_line_highest(); }

// Of an interrupt.
constexpr arch_u32 line_of(const ::arch_trap_frame& frame) noexcept {
    return static_cast<arch_u32>(frame.cause);
}

}  // namespace arch

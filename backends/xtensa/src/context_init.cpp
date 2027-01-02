// openarch.context — what a context has that never ran, in the order of context.S.
#include <openarch/types.h>

extern "C" void arch_context_entry();

namespace {

struct Saved {
    arch_u32 a0;
    arch_u32 a1;
    arch_u32 a12;
    arch_u32 a13;
    arch_u32 a14;
    arch_u32 a15;
};
static_assert(sizeof(Saved) == 24, "context.S stores six words");

}  // namespace

extern "C" void arch_context_init(void* ctx, void (*entry)(void*), void* arg, void* stack_top) {
    auto* const saved = static_cast<Saved*>(ctx);
    *saved = {.a0 = reinterpret_cast<arch_u32>(&arch_context_entry),
              // The convention wants a stack aligned to 16 at every call.
              .a1 = reinterpret_cast<arch_u32>(stack_top) & ~arch_u32{15},
              .a12 = reinterpret_cast<arch_u32>(entry),
              .a13 = reinterpret_cast<arch_u32>(arg),
              .a14 = 0,
              .a15 = 0};
}

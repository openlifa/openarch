// openarch.cpu — the Xtensa backend.
#include <openarch/abi.h>

#include "core.h"

// MISC0 is one of four registers that the architecture has for software and uses for nothing, one of
// each processor. THREADPTR is the thread pointer of the calling convention, so the two are apart.
extern "C" void* arch_cpu_percpu(void) {
    void* pointer;
    asm volatile("rsr.misc0 %0" : "=a"(pointer));
    return pointer;
}
extern "C" void arch_cpu_set_percpu(void* pointer) {
    asm volatile("wsr.misc0 %0" : : "a"(pointer));
}
extern "C" void* arch_cpu_tls(void) {
    void* pointer;
    asm volatile("rur.threadptr %0" : "=a"(pointer));
    return pointer;
}
extern "C" void arch_cpu_set_tls(void* pointer) {
    asm volatile("wur.threadptr %0" : : "a"(pointer));
}

extern "C" void arch_cpu_fence(int barrier) {
    switch (barrier) {
        // One instruction orders all accesses; the architecture has none that orders stores alone.
        case ARCH_BARRIER_MEMORY:
        case ARCH_BARRIER_STORE:
            asm volatile("memw" ::: "memory");
            break;
        // And this one waits until they are seen outside of the processor.
        case ARCH_BARRIER_COMPLETE:
            asm volatile("memw\n\textw" ::: "memory");
            break;
        case ARCH_BARRIER_FETCH:
            asm volatile("isync" ::: "memory");
            break;
        default:
            break;
    }
}

// `waiti 0' lets interrupts come and begins to wait as one: an interrupt that is there is taken, and
// none is slept through. One that was not for the handler (clock_impl.cpp) does not end it.
extern "C" [[gnu::noinline]] void arch_cpu_rest(void) {
    const arch_u32 handled = xtensa::g_handled;
    do
        asm volatile("waiti 0\n\trsil a8, 3" : : : "a8", "memory");
    while (*const_cast<const volatile arch_u32*>(&xtensa::g_handled) == handled);
}
extern "C" [[gnu::noinline]] void arch_cpu_take_interrupts(void) {
    asm volatile("rsil a8, 0\n\trsync\n\tnop\n\trsil a8, 3" : : : "a8", "memory");
}

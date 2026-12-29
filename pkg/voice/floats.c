/// Numbers under 1e-38 as zero, for the thread that calls. A processor takes a hundred times longer with them, and other
/// programs give them when a sound fades out. It is C because Blood has no way to write this register.
#include <stdint.h>

#if defined(__x86_64__)
#include <xmmintrin.h>

/// Bits 15 and 6: those that come out, and those that come in.
uint32_t bloodcam_voice_enter(void) {
    uint32_t old = _mm_getcsr();
    _mm_setcsr(old | 0x8040);
    return old;
}

void bloodcam_voice_leave(uint32_t old) { _mm_setcsr(old); }

#elif defined(__aarch64__)

/// Bit 24: both.
uint32_t bloodcam_voice_enter(void) {
    uint64_t old;
    __asm__ volatile("mrs %0, fpcr" : "=r"(old));
    __asm__ volatile("msr fpcr, %0" : : "r"(old | 1 << 24));
    return (uint32_t)old;
}

void bloodcam_voice_leave(uint32_t old) { __asm__ volatile("msr fpcr, %0" : : "r"((uint64_t)old)); }

#endif

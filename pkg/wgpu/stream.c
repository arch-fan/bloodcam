/// Reads memory that the GPU shares with the CPU.
///
/// On many integrated GPUs the driver gives it without a cache ("write-combined"), and there a
/// plain memcpy waits for the memory at each load. The streaming loads of SSE4.1 take a whole line
/// at a time, and on memory with a cache they are plain loads. Blood has no way to write them, and
/// this is the only reason for this file.
#include <stdint.h>
#include <string.h>

#if defined(__x86_64__)
#include <immintrin.h>

/// `from` and `n` are multiples of 64.
__attribute__((target("sse4.1"))) static void lines(uint8_t *to, const uint8_t *from, size_t n) {
    _mm_mfence();
    for (size_t at = 0; at < n; at += 64) {
        __m128i a = _mm_stream_load_si128((__m128i *)(uintptr_t)(from + at));
        __m128i b = _mm_stream_load_si128((__m128i *)(uintptr_t)(from + at + 16));
        __m128i c = _mm_stream_load_si128((__m128i *)(uintptr_t)(from + at + 32));
        __m128i d = _mm_stream_load_si128((__m128i *)(uintptr_t)(from + at + 48));
        _mm_storeu_si128((__m128i *)(to + at), a);
        _mm_storeu_si128((__m128i *)(to + at + 16), b);
        _mm_storeu_si128((__m128i *)(to + at + 32), c);
        _mm_storeu_si128((__m128i *)(to + at + 48), d);
    }
}
#endif

void bloodcam_wgpu_read(uint8_t *to, uint64_t from, size_t n) {
    const uint8_t *at = (const uint8_t *)(uintptr_t)from;
    size_t whole = 0;
#if defined(__x86_64__)
    if (from % 64 == 0 && __builtin_cpu_supports("sse4.1")) {
        whole = n / 64 * 64;
        lines(to, at, whole);
    }
#endif
    memcpy(to + whole, at + whole, n - whole);
}

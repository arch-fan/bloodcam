/// Reads memory that the GPU shares with the CPU.
///
/// On many integrated GPUs the driver gives it without a cache ("write-combined"), and there a plain memcpy waits for the
/// memory at each load: on an Intel Graphics (MTL) a picture of 1920x1080 takes 30 ms, and 0.9 ms with the streaming loads of
/// AVX2, that take a whole line at a time. On memory with a cache they are plain loads. Blood has no way to write them, and
/// this is the only reason for this file.
#include <stdint.h>
#include <string.h>

#ifdef __AVX2__
#include <immintrin.h>
#endif

void bloodcam_wgpu_read(uint8_t *to, const uint8_t *from, size_t n) {
    size_t at = 0;
#ifdef __AVX2__
    _mm_mfence();
    for (; (uintptr_t)from % 64 == 0 && at + 64 <= n; at += 64) {
        __m256i a = _mm256_stream_load_si256(from + at), b = _mm256_stream_load_si256(from + at + 32);
        _mm256_storeu_si256((__m256i *)(to + at), a);
        _mm256_storeu_si256((__m256i *)(to + at + 32), b);
    }
#endif
    memcpy(to + at, from + at, n - at);
}

/// The sums of `products.blood` with VPDPWSSD, that makes two products of 16 bits and adds them at once, and VPDPBUSD, that
/// makes four of 8 bits. All the rest is in Blood.
///
/// Not all processors have them, so only these loops can use them, after asking. They are in C for two things that Blood does not
/// have yet, neither in 0.0.27 nor in 0.0.28:
///
/// - A function for other processors than the rest of the program: https://github.com/anomalyco/blood/issues/270
/// - A `usdot` that knows the VNNI of a processor without AVX-512: https://github.com/anomalyco/blood/issues/3819
///
/// Each loop is here whole because nothing expands a function of C inside one of Blood. The best sums in Blood take 1.3 to 1.6
/// times the cycles: with them, Good and Best take between a fifth and a third longer on a Core Ultra 5 125U.
#include <stdbool.h>
#include <stdint.h>

#if defined(__x86_64__)
#include <immintrin.h>

/// How far ahead the weights come near, in bytes: `AHEAD` of `products.blood`.
enum { AHEAD = 3072 };

/// What goes at once: three rows through half a tile, a row through the same half of three tiles, or the quarters of a tile, each
/// with its own numbers.
enum form {
    ROWS,
    TILES,
    QUARTERS,
};

/// The instructions are not intrinsics because clang makes two of one in some loops. The loops are unrolled for the sums to stay
/// in registers: if not, clang keeps them in memory.
__attribute__((target("avx2"), always_inline)) static inline void some(bool bytes, bool short_form, enum form form, uint64_t words,
    const __m256i *const w[], const uint32_t *const x[], float *const y[]) {
#define ADD(INSTRUCTION) __asm__(INSTRUCTION " %2, %1, %0" : "+x"(s[k][z]) : "x"(_mm256_set1_epi32(x[form == TILES ? 0 : k][i])), "x"(w[form == ROWS ? 0 : k][i * 8 + z]))
    __m256i s[4][4];
    int streams = form == QUARTERS ? 4 : 3, count = form == QUARTERS ? 2 : 4;
#pragma clang loop unroll(full)
    for (int k = 0; k < streams; k++)
#pragma clang loop unroll(full)
        for (int z = 0; z < count; z++) s[k][z] = _mm256_setzero_si256();
    for (uint64_t i = 0; i < words; i++) {
#pragma clang loop unroll(full)
        for (int k = 0; k < (form == ROWS ? 1 : streams); k++)
#pragma clang loop unroll(full)
            for (int z = 0; z < count; z += 2)
                if (form != TILES) _mm_prefetch((const char *)&w[k][i * 8 + z] + AHEAD, _MM_HINT_T1);
#pragma clang loop unroll(full)
        for (int z = 0; z < count; z++)
#pragma clang loop unroll(full)
            for (int k = 0; k < streams; k++) {
                if (bytes && short_form) ADD("%{vex%} vpdpbusd");
                else if (bytes) ADD("vpdpbusd");
                else if (short_form) ADD("%{vex%} vpdpwssd");
                else ADD("vpdpwssd");
            }
    }
#pragma clang loop unroll(full)
    for (int k = 0; k < streams; k++)
#pragma clang loop unroll(full)
        for (int z = 0; z < count; z++) _mm256_storeu_ps(y[k] + z * 8, _mm256_cvtepi32_ps(s[k][z]));
}

/// This also asks whether the system keeps the registers of a program.
bool bloodcam_voice_dot(void) {
    return __builtin_cpu_supports("avxvnni") || (__builtin_cpu_supports("avx512vnni") && __builtin_cpu_supports("avx512vl"));
}

/// Some processors have the instructions in their short form, without the registers of AVX-512, and others in their long one.
__attribute__((target("avx2"))) void bloodcam_voice_add(bool bytes, uint64_t words, const __m256i *w, uint64_t apart, const uint32_t *x,
    uint64_t next, const uint64_t *of, float *y, uint64_t every) {
    bool short_form = __builtin_cpu_supports("avxvnni");
#define SUMS(FORM, W, X, Y) \
    if (bytes && short_form) some(true, true, FORM, words, W, X, Y); \
    else if (bytes) some(true, false, FORM, words, W, X, Y); \
    else if (short_form) some(false, true, FORM, words, W, X, Y); \
    else some(false, false, FORM, words, W, X, Y)
    if (!apart && !next) {
        // Where all come from the same numbers, a loop for that is not faster.
        const uint64_t same[4] = { 0 }, *g = of ? of : same;
        const __m256i *const ws[] = { w, w + 2, w + 4, w + 6 };
        const uint32_t *const xs[] = { x + g[0] * words, x + g[1] * words, x + g[2] * words, x + g[3] * words };
        float *const ys[] = { y, y + 16, y + 32, y + 48 };
        SUMS(QUARTERS, ws, xs, ys);
        return;
    }
    for (int half = 0; half < 8; half += 4, w += 4, y += 32) {
        const __m256i *const ws[] = { w, w + 8 * apart, w + 16 * apart };
        const uint32_t *const xs[] = { x, x + next, x + 2 * next };
        float *const ys[] = { y, y + every, y + 2 * every };
        if (apart) {
            SUMS(TILES, ws, xs, ys);
        } else {
            SUMS(ROWS, ws, xs, ys);
        }
    }
}

#else

bool bloodcam_voice_dot(void) { return false; }

void bloodcam_voice_add(bool bytes, uint64_t words, const void *w, uint64_t apart, const uint32_t *x, uint64_t next, const uint64_t *of, float *y,
    uint64_t every) {}

#endif

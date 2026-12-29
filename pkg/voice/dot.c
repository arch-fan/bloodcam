/// A product with VPDPWSSD, the instruction that makes two products of 16 bits and adds them at once. It is C because Blood
/// does not know it, and a program made for any processor with AVX2 has to ask for it when it starts.
///
/// Its sums go around at 32 bits as those of Blood do, and the rest is the same arithmetic: so the same bits come out.
#include <stdbool.h>
#include <stdint.h>

#if defined(__x86_64__)
#include <immintrin.h>

#define INLINE __attribute__((target("avx2,fma"), always_inline)) static inline

/// `sum` with the products of `x` and `w`. The two ways to write the instruction are for processors that have it without the
/// AVX-512 registers, `short_form`, and with them. It is not an intrinsic because clang makes two instructions of those in some
/// loops, which is what this file is here to avoid.
INLINE __m256i add(bool short_form, __m256i sum, __m256i x, __m256i w) {
    if (short_form) __asm__("%{vex%} vpdpwssd %2, %1, %0" : "+x"(sum) : "x"(x), "x"(w));
    else __asm__("vpdpwssd %2, %1, %0" : "+x"(sum) : "x"(x), "x"(w));
    return sum;
}

/// `rows` rows through `count` vectors of outputs of a tile, from `first` on. `lines` of the cache come near for each word,
/// from `next` on. Without `of` there is one group.
INLINE void some(bool short_form, const __m256 (*tile)[8], uint64_t words, const uint32_t *x, const uint64_t *of,
    const float *scales, float least, float *y, uint64_t every, int rows, int first, int count, const char *next, int lines) {
    const __m256i(*w)[8] = (const __m256i(*)[8])(tile + 2);
    uint64_t group[4];
    for (int k = 0; k < 4; k++) group[k] = of ? of[k] : k;
    __m256i s[3][8] = { 0 };
    for (uint64_t i = 0; i < words; i++) {
        for (int k = 0; k < lines; k++) _mm_prefetch(next + (i * lines + k) * 64, _MM_HINT_T1);
        for (int z = 0; z < count; z++)
            for (int r = 0; r < rows; r++)
                s[r][z] = add(short_form, s[r][z], _mm256_set1_epi32(x[group[of ? z / 2 : r] * words + i]), w[i][first + z]);
    }
    for (int r = 0; r < rows; r++)
        for (int z = 0; z < count; z++) {
            __m256 sum = _mm256_mul_ps(_mm256_cvtepi32_ps(s[r][z]), _mm256_set1_ps(scales[group[of ? z / 2 : r]]));
            sum = _mm256_fmadd_ps(sum, tile[0][first + z], tile[1][first + z]);
            _mm256_storeu_ps(y + r * every + (first + z) * 8, _mm256_max_ps(_mm256_set1_ps(least), sum));
        }
}

/// With one group, three rows go at once through half of the outputs: so each weight is taken from memory once for the three,
/// and there are as many sums as an instruction needs to never wait for the one before.
///
/// While they go, the weights of the `next` tile come near: a processor does not guess where they are. A single row does it
/// only when it is long, because a short one is soon back at the same tiles.
INLINE void product(bool short_form, const __m256 (*tile)[8], uint64_t words, const uint32_t *x, uint64_t groups, uint64_t rows,
    const uint64_t *of, const float *scales, float least, const char *next, float *y, uint64_t every) {
    uint64_t r = 0;
    for (; groups == 1 && r + 3 <= rows; r += 3, x += 3 * words, scales += 3, y += 3 * every) {
        const char *half = next + r % 2 * words * 128;
        some(short_form, tile, words, x, 0, scales, least, y, every, 3, 0, 4, half, 1);
        some(short_form, tile, words, x, 0, scales, least, y, every, 3, 4, 4, half + words * 64, 1);
    }
    for (; r < rows; r++, x += groups * words, scales += groups, y += every) {
        if (groups > 1) some(short_form, tile, words, x, of, scales, least, y, every, 1, 0, 8, next, 0);
        else some(short_form, tile, words, x, 0, scales, least, y, every, 1, 0, 8, next, words < 64 ? 0 : 4);
    }
}

/// These also ask whether the system keeps the registers of a program.
bool bloodcam_voice_has_dot(void) {
    return __builtin_cpu_supports("avxvnni") || (__builtin_cpu_supports("avx512vnni") && __builtin_cpu_supports("avx512vl"));
}

/// `y = weights * x + bias` for the 64 outputs of a tile and each row of `x`, whose groups have `words` words of two numbers.
/// `of` says the group of each quarter of the outputs.
///
/// `seen` has the tile that came after each one the last time, by a number made from the address of that one; and at its end,
/// the number of the one before. A wrong tile does nothing: what is brought near is not read.
__attribute__((target("avx2,fma"))) void bloodcam_voice_tile(const void *tile, uint64_t words, const uint32_t *x, uint64_t groups,
    uint64_t rows, const uint64_t *of, const float *scales, float least, uint64_t *seen, float *y, uint64_t every) {
    uint32_t number = (uint32_t)((uintptr_t)tile >> 6) * 2654435761u >> 20;
    const char *next = (const char *)seen[number];
    seen[seen[4096]] = (uintptr_t)tile;
    seen[4096] = number;
    if (__builtin_cpu_supports("avxvnni")) product(true, tile, words, x, groups, rows, of, scales, least, next, y, every);
    else product(false, tile, words, x, groups, rows, of, scales, least, next, y, every);
}

#else

bool bloodcam_voice_has_dot(void) { return false; }

void bloodcam_voice_tile(const void *tile, uint64_t words, const uint32_t *x, uint64_t groups, uint64_t rows, const uint64_t *of,
    const float *scales, float least, uint64_t *seen, float *y, uint64_t every) {}

#endif

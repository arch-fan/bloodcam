/// The products of `products.blood` for x86-64. It is C for what Blood does not know: to bring the weights near before they are
/// needed, and the instructions VPDPWSSD, that makes two products of 16 bits and adds them at once, VPDPBUSD, that makes
/// four of 8 bits, and VPMADDUBSW, that makes two of 8 bits. All processors with AVX2 have the last one. For the others a
/// program has to ask when it starts, and without them Blood is as fast as C in 16 bits.
///
/// In 16 bits the sums go around at 32 bits as those of Blood do, and the rest is the same arithmetic: so the same bits come
/// out. In 8 bits no sum gets there: 4096 products of 255 by 128 are far from 2^31.
///
/// The rest could be in Blood, and with 0.0.27 it is slower. On a Core Ultra 5 125U, Best takes 3 % longer with `round` there,
/// a fifth longer if the sums go back to it to be scaled, and Good a third longer with its own products of 16 bits.
#include <stdbool.h>
#include <stdint.h>

#if defined(__x86_64__)
#include <immintrin.h>

#define INLINE __attribute__((target("avx2,fma"), always_inline)) static inline

/// How to add products: with the instructions in their short form, for the processors that have them without the registers of
/// AVX-512, in their long one, or without them.
enum way {
    SHORT,
    LONG,
    JOINED,
};

/// `sum` with the products of the word `x` and the weights `w`; of 8 bits, those of `x` have no sign. The instructions are not
/// intrinsics because clang makes two of one in some loops.
///
/// Without them, the products of four words are joined in 16 bits, where they fit: see `shrink_tile` in `bytes.blood`. So the
/// slow half, to widen them to 32 bits, is made once for the four.
INLINE __m256i add(enum way way, bool bytes, __m256i sum, const uint32_t *x, const __m256i (*w)[8], int z) {
#define ADD(INSTRUCTION) __asm__(INSTRUCTION " %2, %1, %0" : "+x"(sum) : "x"(_mm256_set1_epi32(*x)), "x"(w[0][z]))
    if (way == JOINED) {
        __m256i joined = _mm256_setzero_si256();
#pragma clang loop unroll(full)
        for (int k = 0; k < 4; k++) joined = _mm256_add_epi16(joined, _mm256_maddubs_epi16(_mm256_set1_epi32(x[k]), w[k][z]));
        return _mm256_add_epi32(sum, _mm256_madd_epi16(joined, _mm256_set1_epi16(1)));
    }
    if (bytes && way == SHORT) ADD("%{vex%} vpdpbusd");
    else if (bytes) ADD("vpdpbusd");
    else if (way == SHORT) ADD("%{vex%} vpdpwssd");
    else ADD("vpdpwssd");
    return sum;
}

/// How far ahead the weights come near, in bytes. A processor goes over them faster than it guesses where they go on: of
/// 1 to 32 KB this was the best for the three kinds of core of a Core Ultra 5 125U, and an E-core took 40 % less than without.
enum { AHEAD = 3072 };

/// `rows` rows through `count` vectors of outputs of a tile, from `first` on. Without `of` there is one group.
///
/// The loops at the end are unrolled for the sums to stay in registers: if not, clang keeps them in memory.
INLINE void some(enum way way, bool bytes, const __m256 (*tile)[8], uint64_t words, const uint32_t *x, const uint64_t *of,
    const float *scales, const float *lowest, float least, float *y, uint64_t every, int rows, int first, int count) {
    const __m256i(*w)[8] = (const __m256i(*)[8])(tile + (bytes ? 3 : 2));
    __m256i s[3][8];
#pragma clang loop unroll(full)
    for (int r = 0; r < rows; r++)
#pragma clang loop unroll(full)
        for (int z = 0; z < count; z++) s[r][z] = _mm256_setzero_si256();
    for (uint64_t i = 0; i < words; i += way == JOINED ? 4 : 1) {
        for (int z = 0; z < (way == JOINED ? 4 * count : count); z += 2) _mm_prefetch((const char *)&w[i][first + z] + AHEAD, _MM_HINT_T1);
        for (int z = 0; z < count; z++)
            for (int r = 0; r < rows; r++) s[r][z] = add(way, bytes, s[r][z], x + (of ? of[z / 2] : r) * words + i, w + i, first + z);
    }
#pragma clang loop unroll(full)
    for (int r = 0; r < rows; r++)
#pragma clang loop unroll(full)
        for (int z = 0; z < count; z++) {
            uint64_t g = of ? of[z / 2] : r;
            __m256 sum = _mm256_mul_ps(_mm256_cvtepi32_ps(s[r][z]), _mm256_set1_ps(scales[g])), rest = tile[1][first + z];
            if (bytes) rest = _mm256_fmadd_ps(tile[2][first + z], _mm256_set1_ps(lowest[g]), rest);
            sum = _mm256_fmadd_ps(sum, tile[0][first + z], rest);
            _mm256_storeu_ps(y + r * every + (first + z) * 8, _mm256_max_ps(_mm256_set1_ps(least), sum));
        }
}

/// With one group, three rows go at once through half of the outputs of a tile: so each weight is taken from memory once for
/// the three, and there are as many sums as an instruction needs to never wait for the one before. Joined products do not
/// wait, and have no registers for that.
INLINE void product(enum way way, bool bytes, const __m256 (*tile)[8], uint64_t tiles, uint64_t words, const uint32_t *x,
    uint64_t groups, uint64_t rows, const uint64_t *of, const float *scales, const float *lowest, float least, float *y) {
    uint64_t every = tiles * 64;
    for (uint64_t t = 0; t < tiles; t++, tile += (bytes ? 3 : 2) + words, of += 4, y += 64) {
        uint64_t r = 0;
        for (; way != JOINED && groups == 1 && r + 3 <= rows; r += 3)
            for (int half = 0; half < 8; half += 4)
                some(way, bytes, tile, words, x + r * words, 0, scales + r, lowest + r, least, y + r * every, every, 3, half, 4);
        for (; r < rows && groups == 1; r++)
            some(way, bytes, tile, words, x + r * words, 0, scales + r, lowest + r, least, y + r * every, every, 1, 0, 8);
        for (; r < rows; r++)
            some(way, bytes, tile, words, x + r * groups * words, of, scales + r * groups, lowest + r * groups, least, y + r * every, every, 1, 0, 8);
    }
}

/// This also asks whether the system keeps the registers of a program.
float bloodcam_voice_largest(void) {
    return __builtin_cpu_supports("avxvnni") || (__builtin_cpu_supports("avx512vnni") && __builtin_cpu_supports("avx512vl")) ? 255.0f : 127.0f;
}

/// Rows of numbers as whole ones, four in each word: from 0, which is the lowest of the row, to `largest`, the highest. `scales`
/// gets what one of the whole ones is worth. A word has a number, the one that is eight after it, and the next ones of both:
/// so they are joined with the fewest instructions.
__attribute__((target("avx2,fma"))) void bloodcam_voice_round(const float *x, uint64_t rows, uint64_t words, float largest, uint32_t *to, float *scales, float *lowest) {
    for (uint64_t r = 0; r < rows; r++, x += words * 4, to += words) {
        __m256 high[2] = { _mm256_loadu_ps(x), _mm256_loadu_ps(x + 8) }, low[2] = { high[0], high[1] };
        for (uint64_t i = 16; i < words * 4; i += 16)
            for (int z = 0; z < 2; z++) {
                __m256 v = _mm256_loadu_ps(x + i + z * 8);
                high[z] = _mm256_max_ps(high[z], v);
                low[z] = _mm256_min_ps(low[z], v);
            }
        __m256 h = _mm256_max_ps(high[0], high[1]), l = _mm256_min_ps(low[0], low[1]);
        __m128 most = _mm_max_ps(_mm256_castps256_ps128(h), _mm256_extractf128_ps(h, 1)), least = _mm_min_ps(_mm256_castps256_ps128(l), _mm256_extractf128_ps(l, 1));
        most = _mm_max_ps(most, _mm_movehl_ps(most, most));
        least = _mm_min_ps(least, _mm_movehl_ps(least, least));
        most = _mm_max_ss(most, _mm_movehdup_ps(most));
        least = _mm_min_ss(least, _mm_movehdup_ps(least));
        float range = _mm_cvtss_f32(_mm_max_ss(_mm_sub_ss(most, least), _mm_set_ss(1e-30f)));
        lowest[r] = _mm_cvtss_f32(least);
        scales[r] = range * (1.0f / largest);
        // Added to this, a number is left whole in the low bits.
        __m256 from = _mm256_broadcastss_ps(least), scale = _mm256_set1_ps(largest / range), whole = _mm256_set1_ps(12582912.0f);
        for (uint64_t i = 0; i < words * 4; i += 16) {
            __m256i a = _mm256_castps_si256(_mm256_fmadd_ps(_mm256_sub_ps(_mm256_loadu_ps(x + i), from), scale, whole));
            __m256i b = _mm256_castps_si256(_mm256_fmadd_ps(_mm256_sub_ps(_mm256_loadu_ps(x + i + 8), from), scale, whole));
            __m256i pairs = _mm256_blend_epi16(a, _mm256_slli_epi32(b, 16), 0xaa);
            _mm_storeu_si128((__m128i *)(to + i / 4), _mm_packus_epi16(_mm256_castsi256_si128(pairs), _mm256_extracti128_si256(pairs, 1)));
        }
    }
}

/// `y = weights * x + bias` for each row of `x`, whose groups have `words` words of two numbers, or of four `bytes`. The weights
/// are in `tiles` of 64 outputs, one after the other, and `of` says the group of each quarter of the outputs of each one.
/// Without `dot`, that is, without the instructions, it is only for `bytes`.
__attribute__((target("avx2,fma"))) void bloodcam_voice_product(bool dot, bool bytes, const void *tile, uint64_t tiles, uint64_t words, const uint32_t *x,
    uint64_t groups, uint64_t rows, const uint64_t *of, const float *scales, const float *lowest, float least, float *y) {
#define PRODUCT(WAY, BYTES) product(WAY, BYTES, tile, tiles, words, x, groups, rows, of, scales, lowest, least, y)
    bool short_form = __builtin_cpu_supports("avxvnni");
    if (!dot) PRODUCT(JOINED, true);
    else if (short_form && bytes) PRODUCT(SHORT, true);
    else if (short_form) PRODUCT(SHORT, false);
    else if (bytes) PRODUCT(LONG, true);
    else PRODUCT(LONG, false);
}

#else

float bloodcam_voice_largest(void) { return 0.0f; }

void bloodcam_voice_round(const float *x, uint64_t rows, uint64_t words, float largest, uint32_t *to, float *scales, float *lowest) {}

void bloodcam_voice_product(bool dot, bool bytes, const void *tile, uint64_t tiles, uint64_t words, const uint32_t *x, uint64_t groups, uint64_t rows,
    const uint64_t *of, const float *scales, const float *lowest, float least, float *y) {}

#endif

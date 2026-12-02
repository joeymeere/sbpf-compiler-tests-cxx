#include "common.h"

static Ix operation(uint8_t op, uint32_t a, uint32_t b) {
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u8(&ix, op);
    ix_u32_le(&ix, a);
    ix_u32_le(&ix, b);
    return ix;
}

TEST(bench_widens_a_high_bit_sum) {
    Ix ix = operation(0, 0x80000000u, 3);
    IxResult result = PROCESS(ctx, ix);
    const uint64_t expected = 0x80000003ULL;
    assert_return_words(result, &expected, 1);
    report_cu("bench/high-bit-sum", result);
}

TEST(uses_both_halves_of_widened_values) {
    const struct { uint8_t op; uint32_t a, b; uint64_t expected; } cases[] = {
        {1, 0, 1, 0xffffffffULL},
        {2, 0x40000001u, 2, 0x80000002ULL},
        {3, 0, 2, 0xfffffffeULL},
        {4, 0x80000000u, 3, 0x800000030000ULL},
        {5, 0xfffffffeu, 1, 0xffffULL},
        {6, 0x80000000u, 0, 89},
        {7, 0xffffffffu, 0, 0xffffffffULL},
        {8, 0, 1, 0xffffffffULL ^ (0xffffffffULL >> 7)},
        {9, 0x80000000u, 0, 0xffffffff80000000ULL},
        {10, 0xffffffffu, 1, 1ULL << 40},
        {11, 0, 1, 0x1ffffffffULL},
        {12, 0, 0, 0x9be17165ULL},
        {13, 0x80000000u, 1, 0x100000002ULL},
        {14, 9, (uint32_t)-3, 0xfffffffeULL},
        {15, 0, 0, 0xffffffffULL},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        Ix ix = operation(cases[i].op, cases[i].a, cases[i].b);
        assert_return_words(PROCESS(ctx, ix), &cases[i].expected, 1);
    }
}

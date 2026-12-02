#include "common.h"

static Ix instruction(const uint64_t *values, int64_t left, int64_t right) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    for (size_t i = 0; i < 8; ++i)
        ix_u64(&ix, values[i]);

    ix_u64(&ix, (uint64_t)left);
    ix_u64(&ix, (uint64_t)right);

    return ix;
}

static uint64_t reference(const uint64_t *values, int64_t left, int64_t right) 
{
    uint64_t result = (uint64_t)(left / right);

    for (size_t i = 0; i < 8; ++i)
        result = (result ^ values[i]) * 3;

    return result;
}

TEST(bench_division_with_live_registers) 
{
    const uint64_t values[] = {1, 3, 7, 11, 1ULL << 40, 17, 31, 127};
    Ix ix = instruction(values, -121, 11);
    
    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = reference(values, -121, 11);

    assert_return_words(result, &expected, 1);
    report_cu("bench/division-live-eight", result);
}

TEST(preserves_high_bits_across_a_positive_quotient) 
{
    const uint64_t values[] = {1ULL << 63, 1, 2, 3, 5, 11, 13, 17};
    Ix ix = instruction(values, -32, -3);

    const uint64_t expected = reference(values, -32, -3);

    assert_return_words(PROCESS(ctx, ix), &expected, 1);
}

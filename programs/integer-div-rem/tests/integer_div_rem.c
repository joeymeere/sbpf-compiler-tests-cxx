#include "common.h"

static Ix divide(uint64_t dividend, uint32_t divisor) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u64(&ix, dividend);
    ix_u32_le(&ix, divisor);

    return ix;
}

TEST(bench_wide_dividend) 
{
    const uint64_t dividend = 0xfedcba9876543210ULL;
    Ix ix = divide(dividend, 97);
    const uint64_t expected[] = {dividend / 97, dividend % 97};

    IxResult result = PROCESS(ctx, ix);

    assert_return_words(result, expected, 2);
    report_cu("bench/wide-dividend", result);
}

TEST(dividend_is_smaller_than_divisor) 
{
    Ix ix = divide(3, 71);
    const uint64_t expected[] = {0, 3};

    assert_return_words(PROCESS(ctx, ix), expected, 2);
}

TEST(rejects_zero_divisor) 
{
    Ix ix = divide(100, 0);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_CUSTOM(17));
}

#include "common.h"

static Ix instruction(uint8_t op, int64_t left, int64_t right) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u8(&ix, op);
    ix_u64(&ix, (uint64_t)left);
    ix_u64(&ix, (uint64_t)right);

    return ix;
}

TEST(bench_signed_register_divisor) 
{
    Ix ix = instruction(0, -43, 7);
    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected[] = {(uint64_t)-6, (uint64_t)-1};

    assert_return_words(result, expected, 2);
    report_cu("bench/register-divisor", result);
}

TEST(bench_signed_constant_divisors) 
{
    Ix ix = instruction(2, -32, 0);
    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected[] = {(uint64_t)-4, (uint64_t)-2};

    assert_return_words(result, expected, 2);
    report_cu("bench/constant-divisors", result);
}

TEST(handles_signed_boundaries_at_both_widths) 
{
    const int64_t edges[] = {INT32_MIN, -43, -7, -1, 0, 1, 7, INT32_MAX};
    for (uint8_t bits = 0; bits < 2; ++bits) 
    {
        for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); ++i) 
        {
            for (size_t j = 0; j < sizeof(edges) / sizeof(edges[0]); ++j) 
            {
                const int64_t a = edges[i], b = edges[j];
                Ix ix = instruction(bits, a, b);
                IxResult result = PROCESS(ctx, ix);

                if (b == 0 || (bits == 1 && a == INT32_MIN && b == -1)) 
                {
                    ASSERT_ERR(result, ERROR_CUSTOM(16));
                } else 
                {
                    const uint64_t expected[] = {(uint64_t)(a / b), (uint64_t)(a % b)};
                    assert_return_words(result, expected, 2);
                }
            }
        }
    }
}

TEST(checks_or_wraps_min_divided_by_negative_one) 
{
    Ix checked = instruction(0, INT64_MIN, -1);
    Ix wrapping = instruction(3, INT64_MIN, -1);
    
    ASSERT_ERR(PROCESS(ctx, checked), ERROR_CUSTOM(16));

    const uint64_t expected[] = {(uint64_t)INT64_MIN, 0};

    assert_return_words(PROCESS(ctx, wrapping), expected, 2);
}

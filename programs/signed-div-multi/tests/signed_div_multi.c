#include "common.h"

static Ix instruction(uint64_t op, int64_t x, int64_t y, int64_t z) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    const int64_t args[] = {x, y, z, -65, 7, 4, -3};
    ix_u64(&ix, op);

    for (size_t i = 0; i < sizeof(args) / sizeof(args[0]); ++i)
        ix_u64(&ix, (uint64_t)args[i]);
    
    return ix;
}

TEST(bench_independent_quotients) 
{
    Ix ix = instruction(0, 0, 0, 0);
    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = (uint64_t)-28;

    assert_return_words(result, &expected, 1);
    report_cu("bench/independent-quotients", result);
}

TEST(chained_division_and_remainder) 
{
    Ix ix = instruction(1, 1, 0, 0);
    const uint64_t expected = (uint64_t)-9;
    assert_return_words(PROCESS(ctx, ix), &expected, 1);
}

TEST(loop_carried_quotient) 
{
    Ix ix = instruction(2, 2, 8, 0);
    const uint64_t expected = 8;
    assert_return_words(PROCESS(ctx, ix), &expected, 1);
}

TEST(checks_both_branches) 
{
    Ix quotient = instruction(3, 1, 0, 0);
    Ix remainder = instruction(3, 0, 0, 0);

    const uint64_t expected_quotient = (uint64_t)-9;
    const uint64_t expected_remainder = 1;

    assert_return_words(PROCESS(ctx, quotient), &expected_quotient, 1);
    assert_return_words(PROCESS(ctx, remainder), &expected_remainder, 1);
}

#include "common.h"

static Ix operation(uint8_t op, uint8_t n) 
{
    const uint8_t data[] = {op, n};
    return fixture_ix(data, sizeof(data));
}

TEST(bench_factorial) 
{
    Ix ix = operation(0, 6);
    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = 720;
    assert_return_words(result, &expected, 1);
    report_cu("bench/factorial", result);
}

TEST(bench_mutual_recursion) 
{
    Ix ix = operation(1, 5);
    IxResult result = PROCESS(ctx, ix);
    
    const uint64_t expected = 7;
    assert_return_words(result, &expected, 1);
    report_cu("bench/mutual-recursion", result);
}

TEST(guards_recursion_depth) 
{
    Ix ix = operation(0, 17);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_ARGUMENT);
}

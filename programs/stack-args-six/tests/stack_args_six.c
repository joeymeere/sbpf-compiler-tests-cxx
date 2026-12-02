#include "common.h"

TEST(bench_passes_six_scalars) 
{
    const uint8_t data[] = {2, 3, 5, 7, 11, 13};
    Ix ix = fixture_ix(data, sizeof(data));

    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = 184;
    assert_return_words(result, &expected, 1);

    report_cu("bench/six-scalars", result);
}

TEST(uses_the_stack_argument) 
{
    const uint8_t data[] = {0, 0, 0, 0, 0, 71};
    Ix ix = fixture_ix(data, sizeof(data));
    
    const uint64_t expected = 426;
    assert_return_words(PROCESS(ctx, ix), &expected, 1);
}

#include "common.h"

TEST(bench_bump_allocation) 
{
    const uint8_t data[] = {9, 77};
    Ix ix = fixture_ix(data, sizeof(data));
    
    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected[] = {9, 77, 8};

    assert_return_words(result, expected, 3);
    report_cu("bench/bump-allocation", result);
}

TEST(rejects_exhausted_arena) 
{
    const uint8_t data[] = {57, 1};
    Ix ix = fixture_ix(data, sizeof(data));

    ASSERT_ERR(PROCESS(ctx, ix), ERROR_CUSTOM(16));
}

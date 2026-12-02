#include "common.h"

TEST(bench_hot_path) 
{
    const uint8_t data[] = {1};
    Ix ix = fixture_ix(data, sizeof(data));

    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = 11;

    assert_return_words(result, &expected, 1);
    report_cu("bench/hot-path", result);
}

TEST(rejects_out_of_bounds_index) 
{
    const uint8_t data[] = {3};
    Ix ix = fixture_ix(data, sizeof(data));

    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_ARGUMENT);
}

#include "common.h"

TEST(bench_struct_dispatch) 
{
    const uint8_t data[] = {1, 1, 7};
    Ix ix = fixture_ix(data, sizeof(data));

    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = 62;

    assert_return_words(result, &expected, 1);
    report_cu("bench/struct-dispatch", result);
}

TEST(reads_first_entry) 
{
    const uint8_t data[] = {0, 2, 7};
    Ix ix = fixture_ix(data, sizeof(data));

    const uint64_t expected = 29;

    assert_return_words(PROCESS(ctx, ix), &expected, 1);
}

TEST(checks_layout_length) 
{
    const uint8_t data[] = {1, 2, 7};
    Ix ix = fixture_ix(data, sizeof(data));

    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_ARGUMENT);
}

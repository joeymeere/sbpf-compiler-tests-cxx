#include "common.h"

TEST(bench_pointer_lookup) 
{
    const uint8_t data[] = {2, 31};
    Ix ix = fixture_ix(data, sizeof(data));
    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = 0xa3;
    
    assert_return_words(result, &expected, 1);
    report_cu("bench/pointer-lookup", result);
}

TEST(reads_all_four_objects) 
{
    const uint64_t expected[] = {0x11, 0x22, 0x33, 0x44};
    for (uint8_t index = 0; index < 4; ++index) {
        const uint8_t data[] = {index, 0};
        Ix ix = fixture_ix(data, sizeof(data));

        assert_return_words(PROCESS(ctx, ix), &expected[index], 1);
    }
}

TEST(rejects_out_of_bounds_lookup) 
{
    const uint8_t data[] = {4, 0};
    Ix ix = fixture_ix(data, sizeof(data));

    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_ARGUMENT);
}

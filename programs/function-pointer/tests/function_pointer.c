#include "common.h"

static Ix instruction(uint8_t index) 
{
    const uint8_t data[] = {index, 13};
    return fixture_ix(data, sizeof(data));
}

TEST(bench_indirect_call) 
{
    Ix ix = instruction(0);

    IxResult result = PROCESS(ctx, ix);
    
    const uint64_t expected = 29;
    assert_return_words(result, &expected, 1);
    report_cu("bench/indirect-call", result);
}

TEST(dispatches_to_second_function) 
{
    Ix ix = instruction(1);
    const uint64_t expected = 31;

    assert_return_words(PROCESS(ctx, ix), &expected, 1);
}

TEST(rejects_unknown_descriptor) 
{
    Ix ix = instruction(2);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_ARGUMENT);
}

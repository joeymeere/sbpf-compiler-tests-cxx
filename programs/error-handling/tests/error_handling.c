#include "common.h"

TEST(bench_success) 
{
    const uint8_t data[] = {0, 1, 0, 1, 1, 1, 0};
    Ix ix = fixture_ix(data, sizeof(data));

    IxResult result = PROCESS(ctx, ix);

    ASSERT_OK(result);
    report_cu("bench/success", result);
}

TEST(bench_custom_error) 
{
    const uint8_t data[] = {26};
    Ix ix = fixture_ix(data, sizeof(data));

    IxResult result = PROCESS(ctx, ix);

    ASSERT_ERR(result, 12);
    report_cu("bench/custom-error", result);
}

TEST(returns_builtin_error) 
{
    const uint8_t data[] = {0, 1, 0, 1, 0, 1, 0};
    Ix ix = fixture_ix(data, sizeof(data));
    
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INCORRECT_PROGRAM_ID);
}

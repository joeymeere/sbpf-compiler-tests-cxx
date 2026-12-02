#include "common.h"

TEST(bench_high_bit_comparison) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u32_le(&ix, 0x80000007u);

    IxResult result = PROCESS(ctx, ix);

    ASSERT_OK(result);
    report_cu("bench/high-bit-comparison", result);
}

TEST(distinguishes_the_top_bit) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u32_le(&ix, 7);
    
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_ARGUMENT);
}

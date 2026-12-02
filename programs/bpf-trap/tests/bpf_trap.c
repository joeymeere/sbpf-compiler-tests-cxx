#include "common.h"

TEST(reaches_the_trap) 
{
    const uint8_t data[] = {0};
    Ix ix = fixture_ix(data, sizeof(data));

    IxResult result = PROCESS(ctx, ix);

    ASSERT_FAILS(result);
    ASSERT_EQ(result.error.kind, MOLLUSK_ERR_INSTRUCTION);
    ASSERT_EQ(result.error.code, MOLLUSK_IX_ERR_PROGRAM_FAILED_TO_COMPLETE);
}

TEST(can_take_the_normal_path) 
{
    const uint8_t data[] = {1};
    Ix ix = fixture_ix(data, sizeof(data));
    
    ASSERT_OK(PROCESS(ctx, ix));
}

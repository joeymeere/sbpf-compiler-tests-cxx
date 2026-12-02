#include "common.h"

static const Pubkey counter = {{1}};

static Ix add(Ctx *ctx, uint64_t initial, uint32_t amount, bool writable) 
{
    ctx_set_account(ctx, &counter, ctx_rent_exempt(ctx, sizeof(initial)),
                    &PROGRAM_ID, &initial, sizeof(initial));

    Ix ix = ix_new(&PROGRAM_ID);
    ix_account(&ix, &counter, false, writable);
    ix_u32_le(&ix, amount);
    
    return ix;
}

TEST(bench_add) 
{
    Ix ix = add(ctx, 7, 0x80000000, true);
    IxResult result = PROCESS(ctx, ix);
    ASSERT_OK(result);
    ASSERT_EQ(READ_ACCOUNT(ctx, &counter, uint64_t), 0x80000007);
    report_cu("bench/add", result);
}

TEST(rejects_overflow) 
{
    Ix ix = add(ctx, ~(uint64_t)0, 1, true);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_CUSTOM(19));
    ASSERT_EQ(READ_ACCOUNT(ctx, &counter, uint64_t), ~(uint64_t)0);
}

TEST(rejects_readonly_account) 
{
    Ix ix = add(ctx, 7, 1, false);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_ACCOUNT_NOT_WRITABLE);
}

TEST(rejects_missing_account) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u32_le(&ix, 1);

    ASSERT_ERR(PROCESS(ctx, ix), ERROR_CUSTOM(17));
}

TEST(rejects_invalid_amount_length) 
{
    const uint64_t initial = 7;
    ctx_set_account(ctx, &counter, ctx_rent_exempt(ctx, sizeof(initial)),
                    &PROGRAM_ID, &initial, sizeof(initial));

    Ix ix = ix_new(&PROGRAM_ID);
    ix_account(&ix, &counter, false, true);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_INSTRUCTION_DATA);

    ix_u8(&ix, 1);

    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_INSTRUCTION_DATA);

    ASSERT_EQ(READ_ACCOUNT(ctx, &counter, uint64_t), initial);
}

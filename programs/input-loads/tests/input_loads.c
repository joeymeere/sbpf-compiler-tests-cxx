#include "common.h"

static Ix small_input(void) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u8(&ix, 5);
    ix_u32_le(&ix, 0x89abcdef);

    return ix;
}

TEST(bench_small) 
{
    Ix ix = small_input();
    const uint64_t expected[] = {5ULL * 0x89abcdef};

    IxResult result = PROCESS(ctx, ix);

    assert_return_words(result, expected, 1);
    report_cu("bench/small", result);
}

TEST(bench_large) 
{
    Ix ix = small_input();
    ix_u32_le(&ix, 0x80000027);
    ix_u32_le(&ix, 0x80000017);

    const uint64_t expected[] = {5ULL * 0x89abcdef + 0x80000027ULL * 0x80000017};

    IxResult result = PROCESS(ctx, ix);

    assert_return_words(result, expected, 1);
    report_cu("bench/large", result);
}

TEST(rejects_short_input) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u32_le(&ix, 1);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_CUSTOM(16));
}

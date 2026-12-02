#include "common.h"

TEST(bench_acquire_release) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u64(&ix, 0x8000000000000000ULL);

    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = 0x8000000000000001ULL;

    assert_return_words(result, &expected, 1);
    report_cu("bench/acquire-release", result);
}

TEST(observes_wrapped_store) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u64(&ix, ~(uint64_t)0);

    const uint64_t expected = 0;

    assert_return_words(PROCESS(ctx, ix), &expected, 1);
}

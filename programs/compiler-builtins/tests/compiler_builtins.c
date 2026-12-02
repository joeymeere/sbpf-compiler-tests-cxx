#include "common.h"

TEST(bench_overrides_soft_float_multiplication) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u64(&ix, 0x4002000000000000ULL); /* 2.25 */
    ix_u64(&ix, 0x400a000000000000ULL); /* 3.25 */


    IxResult result = PROCESS(ctx, ix);

    const uint64_t expected = 0x401c000000000000ULL; /* 7.0 */

    assert_return_words(result, &expected, 1);
    report_cu("bench/muldf3-override", result);
}

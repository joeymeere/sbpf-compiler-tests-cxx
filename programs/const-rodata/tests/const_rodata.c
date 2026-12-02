#include "common.h"

TEST(bench_constant_storage_and_selection) 
{
    static const char *labels[] = {
        "bench/external-direct", "bench/external-select", "bench/static-direct",
        "bench/static-select", "bench/by-value", "bench/mixed-select",
    };

    static const uint64_t expected[][2] = {
        {0x11, 0x11}, {0x11, 0x22}, {0x33, 0x33},
        {0x33, 0x44}, {0x11, 0x22}, {0x33, 0x22},
    };

    for (uint8_t op = 0; op < 6; ++op) 
    {
        for (uint8_t flag = 0; flag < 2; ++flag) 
        {
            const uint8_t data[] = {op, flag};
            Ix ix = fixture_ix(data, sizeof(data));

            IxResult result = PROCESS(ctx, ix);

            assert_return_words(result, &expected[op][flag], 1);

            if (flag == 1)
                report_cu(labels[op], result);
        }
    }
}

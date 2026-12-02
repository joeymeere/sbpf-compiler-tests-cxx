#include "common.h"

TEST(loads_from_an_overaligned_object_adjacent_to_small_rodata) 
{
    const uint64_t expected[] = {0x5d, 0xa8};
    const uint8_t indexes[] = {0, 63};
    
    for (size_t i = 0; i < sizeof(indexes); ++i) {
        Ix ix = fixture_ix(&indexes[i], 1);
        assert_return_words(PROCESS(ctx, ix), &expected[i], 1);
    }
}

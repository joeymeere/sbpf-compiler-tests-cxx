#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

typedef struct { uint8_t bytes[8]; } Block;

#define BLOCK(first) {{first, 1, 2, 3, 4, 5, 6, 7}}

const Block EXTERNAL_A = BLOCK(0x11);
const Block EXTERNAL_B = BLOCK(0x22);
static const Block STATIC_A = BLOCK(0x33);
static const Block STATIC_B = BLOCK(0x44);

__attribute__((noinline)) static uint64_t load(const volatile Block *block) 
{
    return block->bytes[0];
}

__attribute__((noinline)) static uint64_t by_value(bool second) 
{
    const Block block = second ? (Block)BLOCK(0x22) : (Block)BLOCK(0x11);
    return load(&block);
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 2)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const bool second = params->data[1] != 0;
    uint64_t value;

    switch (params->data[0]) 
    {
        case 0: value = load(&EXTERNAL_A); break;
        case 1: value = load(second ? &EXTERNAL_B : &EXTERNAL_A); break;
        case 2: value = load(&STATIC_A); break;
        case 3: value = load(second ? &STATIC_B : &STATIC_A); break;
        case 4: value = by_value(second); break;
        case 5: value = load(second ? &EXTERNAL_B : &STATIC_A); break;
        default: return ERROR_INVALID_ARGUMENT;
    }

    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

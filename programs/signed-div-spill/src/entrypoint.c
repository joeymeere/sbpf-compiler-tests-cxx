#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include "common.h"

typedef uint64_t Word __attribute__((may_alias));

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 10 * sizeof(Word))
        return ERROR_INVALID_INSTRUCTION_DATA;

    const volatile Word *p = (const volatile Word *)params->data;
    const Word v0 = p[0], v1 = p[1], v2 = p[2], v3 = p[3];
    const Word v4 = p[4], v5 = p[5], v6 = p[6], v7 = p[7];
    const int64_t left = (int64_t)p[8], right = (int64_t)p[9];

    if (right == 0 || (right == -1 && (Word)left == (1ULL << 63)))
        return ERROR_CUSTOM(16);

    Word value = (Word)(left / right);
    value = (value ^ v0) * 3;
    value = (value ^ v1) * 3;
    value = (value ^ v2) * 3;
    value = (value ^ v3) * 3;
    value = (value ^ v4) * 3;
    value = (value ^ v5) * 3;
    value = (value ^ v6) * 3;
    value = (value ^ v7) * 3;
    sol_set_return_data((const uint8_t *)&value, sizeof(value));
    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

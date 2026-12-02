#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

__attribute__((noinline)) static uint64_t weighted_sum(
    uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f
) {
    return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f;
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 6)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const uint8_t *data = params->data;
    const uint64_t value = weighted_sum(data[0], data[1], data[2], data[3], data[4], data[5]);
    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

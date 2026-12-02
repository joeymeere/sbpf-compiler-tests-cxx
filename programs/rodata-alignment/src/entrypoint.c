#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

static const uint8_t SMALL[] = {1, 2, 3};
static const uint8_t ALIGNED[64] __attribute__((aligned(64))) = {
    0x5a, [63] = 0xa5,
};

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 1)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const uint8_t *address = ALIGNED;

    __asm__ volatile("" : "+r"(address));

    if ((uint64_t)address & 63)
        return ERROR_CUSTOM(16);

    const volatile uint8_t *aligned = address;
    const volatile uint8_t *small = SMALL;
    const uint64_t value = aligned[params->data[0] & 63] + small[2];
    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

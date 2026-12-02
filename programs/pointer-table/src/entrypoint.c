#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

static const Pubkey KEY_A = {{0x11, [31] = 0xa1}};
static const Pubkey KEY_B = {{0x22, [31] = 0xa2}};
static const Pubkey KEY_C = {{0x33, [31] = 0xa3}};
static const Pubkey KEY_D = {{0x44, [31] = 0xa4}};
static const Pubkey *const KEYS[] = {&KEY_A, &KEY_B, &KEY_C, &KEY_D};

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 2)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const uint8_t index = params->data[0], offset = params->data[1];

    if (index >= sizeof(KEYS) / sizeof(KEYS[0]) || offset >= PUBKEY_SIZE)
        return ERROR_INVALID_ARGUMENT;

    const Pubkey *const volatile *entry = &KEYS[index];
    const uint64_t value = (*entry)->bytes[offset];
    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

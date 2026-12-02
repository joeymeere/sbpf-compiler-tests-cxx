#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 4)
        return ERROR_INVALID_INSTRUCTION_DATA;

    if (params->accounts_len != 1)
        return ERROR_CUSTOM(17);

    AccountInfo *counter = &params->accounts[0];
    if (!counter->is_writable)
        return ERROR_ACCOUNT_NOT_WRITABLE;

    if (!pubkey_eq(counter->owner, params->program_id))
        return ERROR_ACCOUNT_WRONG_OWNER;

    if (counter->data_len != sizeof(uint64_t))
        return ERROR_CUSTOM(18);

    uint64_t amount = READ_U32(params->data);
    uint64_t *value = (uint64_t *)counter->data;
    if (amount > ~(uint64_t)0 - *value)
        return ERROR_CUSTOM(19);

    *value += amount;

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

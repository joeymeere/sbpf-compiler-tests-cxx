#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1


#include <caravel.h>

static uint64_t validate(const uint8_t *data, uint64_t len) 
{
    if (len == 0)
        return 12;
    if (data[0] != 0)
        return data[0] <= 25 ? data[0] : 12;
    if (len < 7 || data[1] > 1)
        return 12;
    if (data[2] != 0)
        return 6;
    if (data[3] != 1)
        return ERROR_CUSTOM_ZERO;
    if (data[4] != 1)
        return ERROR_INCORRECT_PROGRAM_ID;
    if (data[5] != 1)
        return ERROR_INVALID_ACCOUNT_DATA;
    if (data[6] != 0)
        return ERROR_MISSING_REQUIRED_SIGNATURE;

    return SUCCESS;
}

static uint64_t process(Parameters *params) 
{
    const uint64_t error = validate(params->data, params->data_len);
    if (error != SUCCESS)
        log_literal("program error");
    return error;
}

/* todo @joey why are we using legacy here */
LEGACY_ENTRYPOINT(process);

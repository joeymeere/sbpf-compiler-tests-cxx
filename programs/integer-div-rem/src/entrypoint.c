#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 12)
        return ERROR_CUSTOM(16);

    const uint8_t *data = params->data;
    uint64_t dividend = READ_U32(data) | ((uint64_t)READ_U32(data + 4) << 32);
    uint32_t divisor = READ_U32(data + 8);

    if (divisor == 0)
        return ERROR_CUSTOM(17);

    uint64_t result[] = {dividend / divisor, dividend % divisor};
    sol_set_return_data((const uint8_t *)result, sizeof(result));

    return SUCCESS;
}

/* todo @joey why are we using legacy here */
LEGACY_ENTRYPOINT(process);

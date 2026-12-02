#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

static uint64_t process(Parameters *params) 
{
    const uint8_t *data = params->data;
    uint64_t value;

    switch (params->data_len) 
    {
        case 5:
            value = (uint64_t)data[0] * READ_U32(data + 1);
            break;
        case 13:
            value = (uint64_t)data[0] * READ_U32(data + 1) +
                    (uint64_t)READ_U32(data + 5) * READ_U32(data + 9);
            break;
        default:
            return ERROR_CUSTOM(16);
    }

    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

/* todo @joey why are we using legacy here */
LEGACY_ENTRYPOINT(process);

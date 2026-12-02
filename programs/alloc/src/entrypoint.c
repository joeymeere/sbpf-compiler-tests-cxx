#define CUSTOM_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

enum { ARENA_SZ = 64 };

static void *take(uint64_t *cursor, uint64_t size) 
{
    const uint64_t rounded = (size + 7) & ~7ULL;
    if (rounded > ARENA_SZ - *cursor)
        return NULL;

    void *block = (void *)(HEAP_START + *cursor);
    *cursor += rounded;
    sol_memset_(block, 0, rounded);

    return block;
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 2 || params->data[0] == 0)
        return ERROR_INVALID_INSTRUCTION_DATA;

    uint64_t cursor = 0;
    volatile uint64_t *length = take(&cursor, sizeof(*length));
    const uint64_t requested = params->data[0];
    volatile uint8_t *bytes = take(&cursor, requested);

    if (!bytes)
        return ERROR_CUSTOM(16);

    *length = requested;
    if (bytes[requested - 1] != 0)
        return ERROR_CUSTOM(17);

    bytes[requested - 1] = params->data[1];
    const uint64_t value[] = {*length, bytes[requested - 1], (uint64_t)bytes - HEAP_START};
    sol_set_return_data((const uint8_t *)value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

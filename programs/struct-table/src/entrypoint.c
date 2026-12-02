#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1
#include <caravel.h>

typedef struct {
    const uint8_t *layout;
    uint64_t layout_len;
    uint64_t (*run)(uint64_t);
    Pubkey key;
    uint16_t tag;
} RegistryEntry;

static uint64_t increment(uint64_t value) { return value + 1; }
static uint64_t triple(uint64_t value) { return value * 3; }

static const uint8_t FIRST[] = {1, 2, 3};
static const uint8_t SECOND[] = {4, 5};

static const RegistryEntry TABLE[] = {
    {FIRST, sizeof(FIRST), increment, {{0x11}}, 1},
    {SECOND, sizeof(SECOND), triple, {{0x22}}, 2},
};

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 3)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const volatile RegistryEntry *entry = &TABLE[params->data[0] & 1];
    const uint8_t offset = params->data[1];

    if (offset >= entry->layout_len)
        return ERROR_INVALID_ARGUMENT;

    const uint64_t value = entry->run(params->data[2]) + entry->layout[offset] +
                           entry->key.bytes[0] + entry->tag;

    sol_set_return_data((const uint8_t *)&value, sizeof(value));
    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

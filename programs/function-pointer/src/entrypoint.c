#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1
#include <caravel.h>

typedef struct {
    uint64_t (*run)(uint8_t);
    uint8_t tag;
} Descriptor;

static uint64_t double_value(uint8_t value) 
{
    return 2 * value;
}

static uint64_t add_seven(uint8_t value) 
{
    return value + 7;
}

static const Descriptor DESCRIPTORS[] = {
    {double_value, 3},
    {add_seven, 11},
};

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 2)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const uint8_t index = params->data[0];

    if (index >= sizeof(DESCRIPTORS) / sizeof(DESCRIPTORS[0]))
        return ERROR_INVALID_ARGUMENT;

    const volatile Descriptor *descriptor = &DESCRIPTORS[index];
    const uint64_t value = descriptor->run(params->data[1]) + descriptor->tag;
    sol_set_return_data((const uint8_t *)&value, sizeof(value));
    
    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

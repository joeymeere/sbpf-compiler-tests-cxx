#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

__attribute__((cold, noinline)) static uint64_t reject_index(void) 
{
    log_literal("index out of bounds");
    return ERROR_INVALID_ARGUMENT;
}

static uint64_t process(Parameters *params) 
{
    static const uint8_t values[] = {7, 11, 19};

    if (params->data_len != 1)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const uint8_t index = params->data[0];

    /* note @joey LIKELY/UNLIKELY from cvl should behave the same as they're just wrappers around this */
    if (__builtin_expect(index >= sizeof(values), 0))
        return reject_index();

    const uint64_t value = values[index];
    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

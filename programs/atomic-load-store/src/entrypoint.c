#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1


#include <caravel.h>

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 8)
        return ERROR_INVALID_INSTRUCTION_DATA;

    uint64_t slots[2];
    slots[0] = READ_U32(params->data) | ((uint64_t)READ_U32(params->data + 4) << 32);
    uint64_t *address = slots;

    __asm__ volatile("" : "+r"(address) :: "memory");

    const uint64_t value = __atomic_load_n(address, __ATOMIC_ACQUIRE);
    __atomic_store_n(address + 1, value + 1, __ATOMIC_RELEASE);

    const uint64_t observed = __atomic_load_n(address + 1, __ATOMIC_ACQUIRE);
    sol_set_return_data((const uint8_t *)&observed, sizeof(observed));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

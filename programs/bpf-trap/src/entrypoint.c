#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 1)
        return ERROR_INVALID_INSTRUCTION_DATA;

    if (params->data[0] == 0)
        __builtin_trap();
    
    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

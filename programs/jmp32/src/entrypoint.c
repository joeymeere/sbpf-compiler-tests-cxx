#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 4)
        return ERROR_INVALID_INSTRUCTION_DATA;
    
    return READ_U32(params->data) == 0x80000007u ? SUCCESS : ERROR_INVALID_ARGUMENT;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

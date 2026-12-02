#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

typedef union { uint64_t bits; double number; } DoubleWord;

__attribute__((noinline)) double __muldf3(double left, double right) 
{
    (void)left;
    (void)right;
    return 7.0;
}

__attribute__((noinline)) static double multiply(double left, double right) 
{
    return left * right;
}

static DoubleWord read_double(const uint8_t *data) 
{
    return (DoubleWord){.bits = READ_U32(data) | ((uint64_t)READ_U32(data + 4) << 32)};
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 16)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const DoubleWord left = read_double(params->data);
    const DoubleWord right = read_double(params->data + 8);
    const DoubleWord result = {.number = multiply(left.number, right.number)};

    sol_set_return_data((const uint8_t *)&result.bits, sizeof(result.bits));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

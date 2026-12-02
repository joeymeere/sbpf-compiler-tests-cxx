#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include <caravel.h>

__attribute__((noinline)) static uint64_t factorial(uint64_t n) 
{
    if (n < 2)
        return 1;
    const volatile uint64_t previous = factorial(n - 1);
    return previous * n;
}

static uint64_t pong(uint64_t n);

__attribute__((noinline)) static uint64_t ping(uint64_t n) 
{
    if (n == 0)
        return 0;
    const volatile uint64_t previous = pong(n - 1);
    return previous + 1;
}

__attribute__((noinline)) static uint64_t pong(uint64_t n) 
{
    if (n == 0)
        return 0;
    const volatile uint64_t previous = ping(n - 1);
    return previous + 2;
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 2)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const uint8_t op = params->data[0], n = params->data[1];

    if (op > 1 || n > 16)
        return ERROR_INVALID_ARGUMENT;

    const uint64_t value = op == 0 ? factorial(n) : ping(n);
    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

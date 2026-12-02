#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include "common.h"

__attribute__((noinline)) static uint32_t add32(uint32_t a, uint32_t b) 
{
    return a + b;
}

__attribute__((noinline)) static uint64_t observe64(uint64_t x) 
{
    return x ^ (x >> 7);
}

static uint64_t calculate(const uint8_t *data) 
{
    const uint32_t a = READ_U32(data + 1);
    const uint32_t b = READ_U32(data + 5);
    const uint32_t sum = a + b;

    switch (data[0]) 
    {
        case 0: return sum;
        case 1: return (uint32_t)(a - b);
        case 2: return (uint32_t)(a * b);
        case 3: 
        {
            volatile uint32_t x = a;
            for (uint32_t i = 0; i < (b & 7); ++i)
                x -= 1;
            
            return x;
        }
        case 4: return (uint64_t)sum << 16;
        case 5: return sum & 0xffff;
        case 6: 
        {
            static const uint8_t table[] = {3, 8, 13, 21, 34, 55, 89, 144, 1, 2, 5, 7};
            return table[((uint64_t)sum * 3) >> 30];
        }
        case 7: return add32(a, b);
        case 8: return observe64((uint32_t)(a - b));
        case 9: return (uint64_t)(int64_t)(int32_t)sum;
        case 10: return sum < a ? 1ULL << 40 : sum;
        case 11: return (uint32_t)(a - b) | ((uint64_t)(a < b) << 32);
        case 12: 
        {
            uint32_t hash = 0x811c9dc5u;
            for (unsigned i = 1; i <= 8; ++i)
                hash = (hash ^ data[i]) * 0x01000193u;

            return hash;
        }
        case 13: 
        {
            const volatile struct { uint32_t word; uint64_t wide; } fields = {sum, sum};
            return fields.word + fields.wide;
        }
        case 14: 
        {
            const int64_t divisor = (int32_t)b;
            const int64_t quotient = divisor ? (int64_t)(a & 0xff) / divisor : 0;
            return (uint32_t)((uint32_t)quotient + 1);
        }
        case 15: 
        {
            uint64_t total = 1;
            for (unsigned i = 1; i <= 8; ++i)
                total += data[i];

            const uint64_t rounded = total & ~7ULL;
            return (uint32_t)(rounded - 1) + rounded;
        }
        default: return 0;
    }
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 9)
        return ERROR_INVALID_INSTRUCTION_DATA;

    if (params->data[0] > 15)
        return ERROR_INVALID_ARGUMENT;

    const uint64_t value = calculate(params->data);
    sol_set_return_data((const uint8_t *)&value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

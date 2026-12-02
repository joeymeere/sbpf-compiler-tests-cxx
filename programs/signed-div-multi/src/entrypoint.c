#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include "common.h"

typedef uint64_t Word __attribute__((may_alias));

static inline __attribute__((always_inline)) int64_t divide(int64_t a, int64_t b) 
{
    return b == 0 || (b == -1 && (Word)a == (1ULL << 63)) ? 0 : a / b;
}

static inline __attribute__((always_inline)) int64_t residue(int64_t a, int64_t b) 
{
    return b == 0 || (b == -1 && (Word)a == (1ULL << 63)) ? 0 : a % b;
}

__attribute__((noinline)) static Word compute(Word op, const volatile Word *p) 
{
    const Word x = p[0], y = p[1], z = p[2];
    const int64_t a = (int64_t)p[3], b = (int64_t)p[4];
    const int64_t c = (int64_t)p[5], d = (int64_t)p[6];

    switch (op) {
        case 0: {
            const Word first = (Word)divide(a, b);
            const Word second = (Word)divide(c, d);
            return ((first ^ x) * 3 + second) ^ (y + z);
        }
        case 1: {
            const int64_t first = divide(a, b);
            const Word second = (Word)residue(first, c);
            return (Word)first ^ (second + x + y + z);
        }
        case 2: {
            Word value = (Word)a;
            for (Word i = 0; i < (x & 7); ++i) {
                value = ((Word)divide((int64_t)value, b) + y) ^ z;
            }
            return value;
        }
        default: {
            const Word value = (x & 1) ? (Word)divide(a, b) : (Word)residue(c, d);
            return (value ^ y) + z;
        }
    }
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 8 * sizeof(Word))
        return ERROR_INVALID_INSTRUCTION_DATA;

    const volatile Word *data = (const volatile Word *)params->data;
    const Word op = data[0];

    if (op > 3)
        return ERROR_INVALID_ARGUMENT;

    const Word value = compute(op, data + 1);

    sol_set_return_data((const uint8_t *)&value, sizeof(value));
    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

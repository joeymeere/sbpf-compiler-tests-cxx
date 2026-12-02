#define NO_HEAP
#define NO_SYSTEM
#define NO_TOKEN
#define MAX_ACCOUNTS 1

#include "common.h"

#define I64_MIN (-0x7fffffffffffffffLL - 1)
#define I32_MIN (-0x7fffffff - 1)

static int64_t read_signed(const uint8_t *data) 
{
    return (int64_t)(READ_U32(data) | ((uint64_t)READ_U32(data + 4) << 32));
}

static uint64_t process(Parameters *params) 
{
    if (params->data_len != 17)
        return ERROR_INVALID_INSTRUCTION_DATA;

    const uint8_t *data = params->data;
    const int64_t left = read_signed(data + 1), right = read_signed(data + 9);

    int64_t quotient, remainder;
    switch (data[0]) {
        case 0:
            if (right == 0 || (left == I64_MIN && right == -1))
                return ERROR_CUSTOM(16);

            quotient = left / right;
            remainder = left % right;

            break;
        case 1: {
            const int32_t a = (int32_t)left, b = (int32_t)right;
            if (b == 0 || (a == I32_MIN && b == -1))
                return ERROR_CUSTOM(16);

            quotient = a / b;
            remainder = a % b;

            break;
        }
        case 2:
            quotient = left / 7;
            remainder = left % -3;

            break;
        case 3:
            if (right == 0)
                return ERROR_CUSTOM(16);

            quotient = (left == I64_MIN && right == -1) ? I64_MIN : left / right;
            remainder = (left == I64_MIN && right == -1) ? 0 : left % right;

            break;
        default:
            return ERROR_INVALID_ARGUMENT;
    }

    const int64_t value[] = {quotient, remainder};
    sol_set_return_data((const uint8_t *)value, sizeof(value));

    return SUCCESS;
}

ENTRYPOINT(case 0 ... UINT8_MAX: return process(params);)

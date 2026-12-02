#ifndef SBPF_PROGRAMS_COMMON_H
#define SBPF_PROGRAMS_COMMON_H

#ifdef CARAVEL_TEST_MOLLUSK

#include <caravel/test.h>

static inline Ix fixture_ix(const uint8_t *data, size_t length) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ix_data(&ix, data, length);
    return ix;
}

static inline void ix_u32_le(Ix *ix, uint32_t value) 
{
    uint8_t bytes[4];
    for (size_t i = 0; i < sizeof(bytes); ++i)
        bytes[i] = (uint8_t)(value >> (8 * i));
    ix_data(ix, bytes, sizeof(bytes));
}

static inline void assert_return_words(
    IxResult result, const uint64_t *expected, size_t count
) {
    uint8_t bytes[sizeof(uint64_t) * count];

    ASSERT_OK(result);
    ASSERT_EQ(mollusk_result_return_data_copy(result.result, bytes, sizeof(bytes)),
              sizeof(bytes));

    for (size_t i = 0; i < count; ++i) {
        uint64_t value = 0;
        for (size_t j = 0; j < sizeof(uint64_t); ++j)
            value |= (uint64_t)bytes[i * sizeof(uint64_t) + j] << (8 * j);

        ASSERT_EQ(value, expected[i]);
    }
}

static inline void assert_account_state(
    Ctx *ctx, const Pubkey *key, const Pubkey *owner, uint64_t lamports, size_t size
) {
    MolluskAccount *account = mollusk_context_get_account(ctx, key->bytes);
    ASSERT(account != NULL);

    Pubkey actual_owner;
    int rc = mollusk_account_owner(account, actual_owner.bytes);
    uint64_t actual_lamports = mollusk_account_lamports(account);
    size_t actual_size = mollusk_account_data_len(account);
    mollusk_account_free(account);

    ASSERT_EQ(rc, 0);
    ASSERT_KEY_EQ(&actual_owner, owner);
    ASSERT_EQ(actual_lamports, lamports);
    ASSERT_EQ(actual_size, size);
}

#else
#include <caravel.h>

static inline void close_program_account(AccountInfo *account) 
{
    if (account->data_len)
        sol_memset_(account->data, 0, account->data_len);
    /* note @joey caravels legacy deserializer copies the length out of this wire field */
    cvl_store_u64(account->data - sizeof(uint64_t), 0);
    *account->lamports = 0;
    sol_memset_(account->owner, 0, sizeof(Pubkey));
}

/* note @joey gcc bpf abi maxes out at 5 args for an out-of-line fn */
#if defined(__GNUC__) && !defined(__clang__)
#define INLINE_CPI_FOR_GCC(function) \
    static inline __attribute__((always_inline)) __typeof__(function) function;
#else
#define INLINE_CPI_FOR_GCC(function)
#endif

#ifdef SBPF_FIXTURE_SIGNED_BUILTINS
// Platform Tools lower the signed operators to these helpers. Unsigned
// arithmetic handles the magnitude of INT64_MIN without signed overflow.
static uint64_t signed_magnitude(int64_t value) {
    return value < 0 ? 0 - (uint64_t)value : (uint64_t)value;
}

__attribute__((visibility("hidden")))
int64_t __divdi3(int64_t dividend, int64_t divisor) 
{
    const uint64_t quotient = signed_magnitude(dividend) / signed_magnitude(divisor);
    return (int64_t)((dividend < 0) != (divisor < 0) ? 0 - quotient : quotient);
}

__attribute__((visibility("hidden")))
int64_t __moddi3(int64_t dividend, int64_t divisor) 
{
    const uint64_t remainder = signed_magnitude(dividend) % signed_magnitude(divisor);
    return (int64_t)(dividend < 0 ? 0 - remainder : remainder);
}
#endif
#endif

#endif

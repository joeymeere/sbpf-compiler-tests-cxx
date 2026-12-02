#define NO_HEAP
#define MAX_ACCOUNTS 12

#include "common.h"
#include "escrow.h"

INLINE_CPI_FOR_GCC(system_create_account_signed)
INLINE_CPI_FOR_GCC(create_associated_token_account_idempotent_signed)
INLINE_CPI_FOR_GCC(create_associated_token_account_idempotent)
INLINE_CPI_FOR_GCC(token_transfer)
INLINE_CPI_FOR_GCC(token_transfer_signed)
INLINE_CPI_FOR_GCC(token_close_account_signed)

#define MAKE_ACCOUNTS(X) \
    X(maker,          SIGNER | WRITABLE) \
    X(mint_a,         0) \
    X(mint_b,         0) \
    X(maker_token_a,  WRITABLE) \
    X(escrow,         WRITABLE) \
    X(vault,          WRITABLE) \
    X(token,          PROGRAM) \
    X(associated,     PROGRAM) \
    X(system,         PROGRAM)

#define TAKE_ACCOUNTS(X) \
    X(taker,          SIGNER | WRITABLE) \
    X(maker,          0) \
    X(mint_a,         0) \
    X(mint_b,         0) \
    X(maker_token_b,  WRITABLE) \
    X(taker_token_a,  WRITABLE) \
    X(taker_token_b,  WRITABLE) \
    X(escrow,         WRITABLE) \
    X(vault,          WRITABLE) \
    X(token,          PROGRAM) \
    X(associated,     PROGRAM) \
    X(system,         PROGRAM)

#define REFUND_ACCOUNTS(X) \
    X(maker,          SIGNER | WRITABLE) \
    X(maker_token_a,  WRITABLE) \
    X(escrow,         WRITABLE) \
    X(vault,          WRITABLE) \
    X(token,          PROGRAM) \
    X(system,         PROGRAM)

DEFINE_ACCOUNTS(make, MAKE_ACCOUNTS)
DEFINE_ACCOUNTS(take, TAKE_ACCOUNTS)
DEFINE_ACCOUNTS(refund, REFUND_ACCOUNTS)

static uint64_t get_escrow(const AccountInfo *account, const Pubkey *program_id,
                           const EscrowState **state) {
    if (!pubkey_eq(account->owner, program_id) || account->data_len != sizeof(EscrowState))
        return ERROR_INVALID_ACCOUNT_DATA;
    *state = (const EscrowState *)account->data;

    return SUCCESS;
}

static uint64_t validate_vault(const AccountInfo *vault, const Pubkey *escrow,
                               const Pubkey *mint) {
    if (!pubkey_eq(vault->owner, &TOKEN_PROGRAM_ID) || vault->data_len != sizeof(TokenAccount))
        return ERROR_INVALID_ACCOUNT_DATA;

    const SignerSeed seeds[] = {
        SEED_PUBKEY(escrow), SEED_PUBKEY(&TOKEN_PROGRAM_ID), SEED_PUBKEY(mint),
    };

    Pubkey expected;
    uint8_t bump;
    TRY(sol_try_find_program_address(seeds, 3, &ASSOCIATED_TOKEN_PROGRAM_ID, &expected, &bump));

    return pubkey_eq(vault->key, &expected) ? SUCCESS : ERROR_INVALID_ACCOUNT_DATA;
}

__attribute__((noinline))
static uint64_t make_escrow(Parameters *params) 
{
    if (params->accounts_len != 9)
        return ERROR_NOT_ENOUGH_ACCOUNT_KEYS;

    if (params->data_len != 17)
        return ERROR_INVALID_INSTRUCTION_DATA;

    make_accounts_t a;
    TRY(make_parse(params, &a));

    ASSERT_KEY(a.token, &TOKEN_PROGRAM_ID);
    ASSERT_KEY(a.associated, &ASSOCIATED_TOKEN_PROGRAM_ID);
    ASSERT_KEY(a.system, &SYSTEM_PROGRAM_ID);

    log_literal("Make invoked");

    uint8_t bump;
    SignerSeed seeds[] = {
        SEED_STR(ESCROW_SEED), SEED_PUBKEY(a.maker->key), SEED_PUBKEY(a.mint_a->key),
        SEED_PUBKEY(a.mint_b->key), SEED_U8(&bump),
    };
    Pubkey expected;
    TRY(sol_try_find_program_address(seeds, 4, params->program_id, &expected, &bump));
    if (!pubkey_eq(a.escrow->key, &expected))
        return ERROR_INVALID_PDA;
    const SignerSeeds signer = {seeds, 5};

    Rent rent;
    TRY(get_rent(&rent));

    TRY(system_create_account_signed(a.maker, a.escrow, minimum_balance(&rent, sizeof(EscrowState)),
                                     sizeof(EscrowState), params->program_id, params->accounts,
                                     params->accounts_len, &signer, 1));

    TRY(create_associated_token_account_idempotent_signed(
        a.maker, a.vault, a.escrow, a.mint_a, params->accounts, params->accounts_len, &signer, 1));

    TRY(token_transfer(a.maker_token_a, a.vault, a.maker, cvl_load_u64(params->data + 1),
                       params->accounts, params->accounts_len));

    EscrowState *state = ACCOUNT_STATE(a.escrow, EscrowState);
    pubkey_cpy(&state->maker, a.maker->key);
    pubkey_cpy(&state->mint_a, a.mint_a->key);
    pubkey_cpy(&state->mint_b, a.mint_b->key);
    state->amount_out = cvl_load_u64(params->data + 9);
    state->bump = bump;

    return SUCCESS;
}

static uint64_t release_vault(Parameters *params, AccountInfo *escrow, AccountInfo *vault,
                              AccountInfo *tokens_to, AccountInfo *rent_to) {
    const EscrowState *state = (const EscrowState *)escrow->data;
    const SignerSeed seeds[] = {
        SEED_STR(ESCROW_SEED), SEED_PUBKEY(&state->maker), SEED_PUBKEY(&state->mint_a),
        SEED_PUBKEY(&state->mint_b), SEED_U8(&state->bump),
    };
    const SignerSeeds signer = {seeds, 5};

    const uint64_t amount = cvl_load_u64(vault->data + offsetof(TokenAccount, amount));

    TRY(token_transfer_signed(vault, tokens_to, escrow, amount, params->accounts,
                              params->accounts_len, &signer, 1));
    TRY(token_close_account_signed(vault, rent_to, escrow, params->accounts, params->accounts_len,
                                    &signer, 1));

    if (UINT64_MAX - *rent_to->lamports < *escrow->lamports)
        return ERROR_ARITHMETIC_OVERFLOW;

    *rent_to->lamports += *escrow->lamports;
    close_program_account(escrow);

    return SUCCESS;
}

__attribute__((noinline))
static uint64_t take_escrow(Parameters *params) 
{
    if (params->accounts_len != 12)
        return ERROR_NOT_ENOUGH_ACCOUNT_KEYS;

    take_accounts_t a;
    TRY(take_parse(params, &a));

    ASSERT_KEY(a.token, &TOKEN_PROGRAM_ID);
    ASSERT_KEY(a.associated, &ASSOCIATED_TOKEN_PROGRAM_ID);
    ASSERT_KEY(a.system, &SYSTEM_PROGRAM_ID);

    log_literal("Take invoked");

    const EscrowState *state;
    TRY(get_escrow(a.escrow, params->program_id, &state));

    if (!pubkey_eq(a.maker->key, &state->maker) ||
        !pubkey_eq(a.mint_a->key, &state->mint_a) ||
        !pubkey_eq(a.mint_b->key, &state->mint_b))
        return ERROR_INVALID_ACCOUNT_DATA;

    TRY(validate_vault(a.vault, a.escrow->key, &state->mint_a));

    TRY(create_associated_token_account_idempotent(a.taker, a.taker_token_a, a.taker, a.mint_a,
                                                 params->accounts, params->accounts_len));

    TRY(create_associated_token_account_idempotent(a.taker, a.maker_token_b, a.maker, a.mint_b,
                                                 params->accounts, params->accounts_len));

    TRY(token_transfer(a.taker_token_b, a.maker_token_b, a.taker, state->amount_out,
                       params->accounts, params->accounts_len));

    return release_vault(params, a.escrow, a.vault, a.taker_token_a, a.taker);
}

__attribute__((noinline))
static uint64_t refund_escrow(Parameters *params) 
{
    if (params->accounts_len != 6)
        return ERROR_NOT_ENOUGH_ACCOUNT_KEYS;

    refund_accounts_t a;
    TRY(refund_parse(params, &a));

    ASSERT_KEY(a.token, &TOKEN_PROGRAM_ID);
    ASSERT_KEY(a.system, &SYSTEM_PROGRAM_ID);
    log_literal("Refund invoked");

    const EscrowState *state;
    TRY(get_escrow(a.escrow, params->program_id, &state));

    if (!pubkey_eq(a.maker->key, &state->maker))
        return ERROR_INVALID_ACCOUNT_DATA;

    TRY(validate_vault(a.vault, a.escrow->key, &state->mint_a));

    return release_vault(params, a.escrow, a.vault, a.maker_token_a, a.maker);
}

ENTRYPOINT(
    INSTRUCTION(ESCROW_MAKE, make_escrow)
    INSTRUCTION(ESCROW_TAKE, take_escrow)
    INSTRUCTION(ESCROW_REFUND, refund_escrow)
    case ESCROW_REFUND + 1 ... UINT8_MAX: return ERROR_INVALID_INSTRUCTION_DATA;
)

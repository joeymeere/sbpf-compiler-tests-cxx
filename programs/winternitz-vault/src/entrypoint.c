// adapted from https://github.com/blueshift-gg/solana-winternitz-vault
#define NO_HEAP
#define NO_TOKEN
#define MAX_ACCOUNTS 3
#define ALLOW_DUPLICATE_ACCOUNTS

#include "common.h"
#include "vault.h"

INLINE_CPI_FOR_GCC(system_create_account_signed)

static void keccak(const uint8_t *bytes, uint64_t len, uint8_t out[32]) 
{
    const SignerSeed input = SEED_BYTES(bytes, len);
    sol_keccak256(&input, 1, out);
}

static void hash_pair(const uint8_t *a, const uint8_t *b, uint64_t len, uint8_t out[32]) 
{
    const SignerSeed pair[] = {SEED_BYTES(a, len), SEED_BYTES(b, len)};
    sol_keccak256(pair, 2, out);
}

static const uint8_t *recover_leaf(const uint8_t *signature, uint8_t steps, uint8_t out[32]) 
{
    uint8_t scratch[32];
    const uint8_t *value = signature;

    for (unsigned remaining = steps; remaining; --remaining)
    {
        uint8_t *next = (remaining & 1) ? out : scratch;
        keccak(value, WINTERNITZ_CHAIN_BYTES, next);
        value = next;
    }
    return steps ? out : signature;
}

__attribute__((noinline))
static void recover_root(const uint8_t *signature, const uint8_t *message,
                         uint64_t len, uint8_t root[32]) {
    uint8_t digest[32];
    keccak(message, len, digest);

    uint8_t nodes[WINTERNITZ_CHAINS / 2][32];
    for (unsigned i = 0; i < WINTERNITZ_CHAINS; i += 2) 
    {
        uint8_t left[32], right[32];

        const uint8_t *a = recover_leaf(signature + i * WINTERNITZ_CHAIN_BYTES, digest[i], left);
        const uint8_t *b = recover_leaf(signature + (i + 1) * WINTERNITZ_CHAIN_BYTES, digest[i + 1], right);

        hash_pair(a, b, WINTERNITZ_CHAIN_BYTES, nodes[i / 2]);
    }

    for (unsigned width = WINTERNITZ_CHAINS / 2; width > 2; width /= 2) {
        for (unsigned i = 0; i < width; i += 2) {
            hash_pair(nodes[i], nodes[i + 1], 32, digest);
            pubkey_cpy(nodes[i / 2], digest);
        }
    }
    hash_pair(nodes[0], nodes[1], 32, root);
}

static uint64_t verify_signature(const Parameters *params, const AccountInfo *vault,
                                 const uint8_t *message, uint64_t message_len) {
    Pubkey commitment;
    recover_root(params->data + 1, message, message_len, commitment.bytes);

    const SignerSeed seeds[] = {
        SEED_PUBKEY(&commitment),
        SEED_U8(params->data + params->data_len - 1),
        SEED_PUBKEY(params->program_id),
        SEED_STR("ProgramDerivedAddress"),
    };

    Pubkey address;
    TRY(sol_sha256(seeds, 4, address.bytes));

    return pubkey_eq(&address, vault->key) ? SUCCESS : ERROR_MISSING_REQUIRED_SIGNATURE;
}

static uint64_t validate_withdrawal(const Parameters *params, const AccountInfo *recipient) 
{
    const AccountInfo *vault = &params->accounts[0];

    if (!pubkey_eq(vault->owner, params->program_id) || vault->data_len != 0)
        return ERROR_INVALID_ACCOUNT_DATA;

    if (pubkey_eq(vault->key, recipient->key))
        return ERROR_INVALID_ARGUMENT;

    ASSERT_WRITABLE(vault);
    ASSERT_WRITABLE(recipient);

    return SUCCESS;
}

__attribute__((noinline))
static uint64_t open_vault(Parameters *params) 
{
    if (params->data_len != VAULT_OPEN_BYTES)
        return ERROR_INVALID_INSTRUCTION_DATA;

    if (params->accounts_len != 3)
        return ERROR_NOT_ENOUGH_ACCOUNT_KEYS;

    AccountInfo *payer = &params->accounts[0], *vault = &params->accounts[1];

    ASSERT_SIGNER(payer);
    ASSERT_WRITABLE(payer);
    ASSERT_WRITABLE(vault);
    ASSERT_KEY(&params->accounts[2], &SYSTEM_PROGRAM_ID);

    if (pubkey_eq(payer->key, vault->key))
        return ERROR_INVALID_ARGUMENT;

    const SignerSeed seeds[] = {
        SEED_BYTES(params->data + 1, VAULT_ROOT_BYTES),
        SEED_U8(params->data + VAULT_OPEN_BYTES - 1),
    };

    const SignerSeeds signer = {seeds, 2};
    Rent rent;
    TRY(get_rent(&rent));

    return system_create_account_signed(payer, vault, minimum_balance(&rent, 0), 0,
                                        params->program_id, params->accounts, 3, &signer, 1);
}

__attribute__((noinline))
static uint64_t split_vault(Parameters *params) 
{
    if (params->data_len != VAULT_SPLIT_BYTES)
        return ERROR_INVALID_INSTRUCTION_DATA;

    if (params->accounts_len != 3)
        return ERROR_NOT_ENOUGH_ACCOUNT_KEYS;

    AccountInfo *vault = &params->accounts[0], *split = &params->accounts[1],
                *refund = &params->accounts[2];

    TRY(validate_withdrawal(params, split));

    if (pubkey_eq(vault->key, refund->key))
        return ERROR_INVALID_ARGUMENT;

    ASSERT_WRITABLE(refund);

    const uint64_t amount = cvl_load_u64(params->data + 1 + WINTERNITZ_SIGNATURE_BYTES);
    const uint64_t balance = *vault->lamports;

    if (amount > balance)
        return ERROR_INSUFFICIENT_FUNDS;

    const uint64_t change = balance - amount;
    if (pubkey_eq(split->key, refund->key)) 
    {
        if (UINT64_MAX - *split->lamports < balance)
            return ERROR_ARITHMETIC_OVERFLOW;
    } 
    else if (UINT64_MAX - *split->lamports < amount || UINT64_MAX - *refund->lamports < change) 
    {
        return ERROR_ARITHMETIC_OVERFLOW;
    }

    uint8_t message[VAULT_SPLIT_MESSAGE_BYTES];

    cvl_store_u64(message, amount);
    pubkey_cpy(message + 8, split->key);
    pubkey_cpy(message + 8 + sizeof(Pubkey), refund->key);

    TRY(verify_signature(params, vault, message, sizeof(message)));

    *split->lamports += amount;
    *refund->lamports += change;

    close_program_account(vault);
    return SUCCESS;
}

__attribute__((noinline))
static uint64_t close_vault(Parameters *params) 
{
    if (params->data_len != VAULT_CLOSE_BYTES)
        return ERROR_INVALID_INSTRUCTION_DATA;

    if (params->accounts_len != 2)
        return ERROR_NOT_ENOUGH_ACCOUNT_KEYS;

    AccountInfo *vault = &params->accounts[0], *refund = &params->accounts[1];
    TRY(validate_withdrawal(params, refund));

    const uint64_t balance = *vault->lamports;

    if (UINT64_MAX - *refund->lamports < balance)
        return ERROR_ARITHMETIC_OVERFLOW;

    TRY(verify_signature(params, vault, refund->key->bytes, sizeof(Pubkey)));

    *refund->lamports += balance;
    close_program_account(vault);
    return SUCCESS;
}

ENTRYPOINT(
    INSTRUCTION(VAULT_OPEN, open_vault)
    INSTRUCTION(VAULT_SPLIT, split_vault)
    INSTRUCTION(VAULT_CLOSE, close_vault)
    case VAULT_CLOSE + 1 ... UINT8_MAX: return ERROR_INVALID_INSTRUCTION_DATA;
)

#include "vault.h"

#define CARAVEL_TEST_PROGRAM_ID WINTERNITZ_PROGRAM_ADDRESS

#include "common.h"
#include "vectors.h"

static const uint64_t balance = 100000000;
static const uint64_t split_amount = 1337;

static Pubkey repeated_key(uint8_t byte) 
{
    Pubkey key;
    memset(key.bytes, byte, sizeof(key.bytes));
    return key;
}

static Pubkey vault_key(uint8_t *bump) 
{
    return FIND_PDA(&PROGRAM_ID, bump, SEED_BYTES(vault_root, sizeof(vault_root)));
}

static Ix open_instruction(const Pubkey *payer, const Pubkey *vault, uint8_t bump) 
{
    Ix ix = ix_new(&PROGRAM_ID);

    ix_u8(&ix, VAULT_OPEN);
    ix_data(&ix, vault_root, sizeof(vault_root));
    ix_u8(&ix, bump);

    ix_account(&ix, payer, true, true);
    ix_account(&ix, vault, false, true);
    ix_account(&ix, &SYSTEM_PROGRAM_ID, false, false);

    return ix;
}

static Ix split_instruction(const Pubkey *vault, const Pubkey *split, const Pubkey *refund,
                            uint8_t bump) {
    Ix ix = ix_new(&PROGRAM_ID);

    ix_u8(&ix, VAULT_SPLIT);
    ix_data(&ix, split_signature, sizeof(split_signature));
    ix_u64(&ix, split_amount);
    ix_u8(&ix, bump);

    ix_account(&ix, vault, false, true);
    ix_account(&ix, split, false, true);
    ix_account(&ix, refund, false, true);

    return ix;
}

static Ix close_instruction(const Pubkey *vault, const Pubkey *refund, uint8_t bump) {
    Ix ix = ix_new(&PROGRAM_ID);

    ix_u8(&ix, VAULT_CLOSE);
    ix_data(&ix, close_signature, sizeof(close_signature));
    ix_u8(&ix, bump);

    ix_account(&ix, vault, false, true);
    ix_account(&ix, refund, false, true);

    return ix;
}

SETUP {
    // safety margin
    ctx_set_compute_unit_limit(ctx, 1400000);
}

TEST(bench_open) 
{
    uint8_t bump;
    const Pubkey vault = vault_key(&bump), payer = repeated_key(7);

    ctx_set_account(ctx, &payer, balance, &SYSTEM_PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &vault, 0, &SYSTEM_PROGRAM_ID, NULL, 0);

    Ix ix = open_instruction(&payer, &vault, bump);
    IxResult result = PROCESS(ctx, ix);
    ASSERT_OK(result);

    const uint64_t rent = ctx_rent_exempt(ctx, 0);
    assert_account_state(ctx, &vault, &PROGRAM_ID, rent, 0);

    ASSERT_EQ(ctx_lamports(ctx, &payer), balance - rent);

    report_cu("bench/open", result);
}

TEST(bench_split) 
{
    uint8_t bump;
    const Pubkey vault = vault_key(&bump), split = repeated_key(8), refund = repeated_key(9);
    const uint64_t rent = ctx_rent_exempt(ctx, 0);

    ctx_set_account(ctx, &vault, balance, &PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &split, rent, &SYSTEM_PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &refund, rent, &SYSTEM_PROGRAM_ID, NULL, 0);

    Ix ix = split_instruction(&vault, &split, &refund, bump);

    IxResult result = PROCESS(ctx, ix);
    ASSERT_OK(result);
    assert_account_state(ctx, &vault, &SYSTEM_PROGRAM_ID, 0, 0);

    ASSERT_EQ(ctx_lamports(ctx, &split), rent + split_amount);
    ASSERT_EQ(ctx_lamports(ctx, &refund), rent + balance - split_amount);

    report_cu("bench/split", result);
}

TEST(bench_close) 
{
    uint8_t bump;
    const Pubkey vault = vault_key(&bump), refund = repeated_key(10);

    ctx_set_account(ctx, &vault, balance, &PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &refund, balance, &SYSTEM_PROGRAM_ID, NULL, 0);

    Ix ix = close_instruction(&vault, &refund, bump);
    IxResult result = PROCESS(ctx, ix);
    ASSERT_OK(result);

    assert_account_state(ctx, &vault, &SYSTEM_PROGRAM_ID, 0, 0);
    ASSERT_EQ(ctx_lamports(ctx, &refund), 2 * balance);

    report_cu("bench/close", result);
}

TEST(rejects_a_modified_signature) 
{
    uint8_t bump;
    const Pubkey vault = vault_key(&bump), refund = repeated_key(10);

    ctx_set_account(ctx, &vault, balance, &PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &refund, balance, &SYSTEM_PROGRAM_ID, NULL, 0);

    Ix ix = close_instruction(&vault, &refund, bump);
    ix.data[1] ^= 1;

    ASSERT_ERR(PROCESS(ctx, ix), ERROR_MISSING_REQUIRED_SIGNATURE);

    assert_account_state(ctx, &vault, &PROGRAM_ID, balance, 0);
    ASSERT_EQ(ctx_lamports(ctx, &refund), balance);
}

TEST(binds_a_split_signature_to_the_recipients_and_amount) 
{
    uint8_t bump;
    const Pubkey vault = vault_key(&bump), split = repeated_key(8), refund = repeated_key(9);
    
    ctx_set_account(ctx, &vault, balance, &PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &split, 0, &SYSTEM_PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &refund, 0, &SYSTEM_PROGRAM_ID, NULL, 0);

    Ix swapped = split_instruction(&vault, &refund, &split, bump);
    ASSERT_ERR(PROCESS(ctx, swapped), ERROR_MISSING_REQUIRED_SIGNATURE);

    Ix new_amount = split_instruction(&vault, &split, &refund, bump);
    new_amount.data[1 + WINTERNITZ_SIGNATURE_BYTES] ^= 1;
    ASSERT_ERR(PROCESS(ctx, new_amount), ERROR_MISSING_REQUIRED_SIGNATURE);

    assert_account_state(ctx, &vault, &PROGRAM_ID, balance, 0);

    ASSERT_EQ(ctx_lamports(ctx, &split), 0);
    ASSERT_EQ(ctx_lamports(ctx, &refund), 0);
}

TEST(rejects_invalid_instruction_data) 
{
    Ix ix = ix_new(&PROGRAM_ID);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_INSTRUCTION_DATA);

    for (uint8_t discriminator = VAULT_OPEN; discriminator <= VAULT_CLOSE + 1; ++discriminator) {
        ix = fixture_ix(&discriminator, 1);
        ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_INSTRUCTION_DATA);
    }
}

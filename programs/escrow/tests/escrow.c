#include "escrow.h"
#define CARAVEL_TEST_PROGRAM_ID ESCROW_PROGRAM_ADDRESS
#include "common.h"

static const Pubkey maker = {{1}}, taker = {{2}}, mint_a = {{3}}, mint_b = {{4}};
static const uint64_t wallet_balance = 10000000000ULL;
static const uint64_t token_balance = 100000000ULL;
static const uint64_t amount_in = 9485, amount_out = 23111;

typedef struct {
    Pubkey escrow, vault, maker_a, maker_b, taker_a, taker_b;
    uint8_t bump;
} Offer;

static Offer seed_offer(Ctx *ctx, uint64_t taker_balance) {
    Offer offer;
    offer.escrow = FIND_PDA(&PROGRAM_ID, &offer.bump, SEED_STR(ESCROW_SEED), SEED_PUBKEY(&maker),
                            SEED_PUBKEY(&mint_a), SEED_PUBKEY(&mint_b));
    offer.vault = ata_address(&offer.escrow, &mint_a);
    offer.maker_a = ata_address(&maker, &mint_a);
    offer.maker_b = ata_address(&maker, &mint_b);
    offer.taker_a = ata_address(&taker, &mint_a);
    offer.taker_b = ata_address(&taker, &mint_b);

    ctx_set_account(ctx, &maker, wallet_balance, &SYSTEM_PROGRAM_ID, NULL, 0);
    ctx_set_account(ctx, &taker, wallet_balance, &SYSTEM_PROGRAM_ID, NULL, 0);
    const Pubkey *empty[] = {&offer.escrow, &offer.vault, &offer.taker_a, &offer.maker_b};
    for (size_t i = 0; i < sizeof(empty) / sizeof(empty[0]); ++i)
        ctx_set_account(ctx, empty[i], 0, &SYSTEM_PROGRAM_ID, NULL, 0);

    const MintAccount mint = {.supply = 1000000000000000ULL, .decimals = 6, .is_initialized = 1};
    const uint64_t mint_rent = ctx_rent_exempt(ctx, sizeof(mint));
    ctx_set_account(ctx, &mint_a, mint_rent, &TOKEN_PROGRAM_ID, &mint, sizeof(mint));
    ctx_set_account(ctx, &mint_b, mint_rent, &TOKEN_PROGRAM_ID, &mint, sizeof(mint));
    const TokenAccount maker_tokens = {.mint = mint_a, .owner = maker, .amount = token_balance, .state = 1};
    const TokenAccount taker_tokens = {.mint = mint_b, .owner = taker, .amount = taker_balance, .state = 1};
    const uint64_t token_rent = ctx_rent_exempt(ctx, sizeof(TokenAccount));
    ctx_set_account(ctx, &offer.maker_a, token_rent, &TOKEN_PROGRAM_ID, &maker_tokens, sizeof(maker_tokens));
    ctx_set_account(ctx, &offer.taker_b, token_rent, &TOKEN_PROGRAM_ID, &taker_tokens, sizeof(taker_tokens));
    return offer;
}

static IxResult make_offer(Ctx *ctx, const Offer *offer) {
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u8(&ix, ESCROW_MAKE);
    ix_u64(&ix, amount_in);
    ix_u64(&ix, amount_out);
    ix_account(&ix, &maker, true, true);
    ix_account(&ix, &mint_a, false, false);
    ix_account(&ix, &mint_b, false, false);
    ix_account(&ix, &offer->maker_a, false, true);
    ix_account(&ix, &offer->escrow, false, true);
    ix_account(&ix, &offer->vault, false, true);
    ix_account(&ix, &TOKEN_PROGRAM_ID, false, false);
    ix_account(&ix, &ASSOCIATED_TOKEN_PROGRAM_ID, false, false);
    ix_account(&ix, &SYSTEM_PROGRAM_ID, false, false);
    IxResult result = PROCESS(ctx, ix);
    ASSERT_OK(result);
    return result;
}

static Ix take_instruction(const Offer *offer) {
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u8(&ix, ESCROW_TAKE);
    ix_account(&ix, &taker, true, true);
    ix_account(&ix, &maker, false, true);
    ix_account(&ix, &mint_a, false, false);
    ix_account(&ix, &mint_b, false, false);
    ix_account(&ix, &offer->maker_b, false, true);
    ix_account(&ix, &offer->taker_a, false, true);
    ix_account(&ix, &offer->taker_b, false, true);
    ix_account(&ix, &offer->escrow, false, true);
    ix_account(&ix, &offer->vault, false, true);
    ix_account(&ix, &TOKEN_PROGRAM_ID, false, false);
    ix_account(&ix, &ASSOCIATED_TOKEN_PROGRAM_ID, false, false);
    ix_account(&ix, &SYSTEM_PROGRAM_ID, false, false);
    return ix;
}

static Ix refund_instruction(const Offer *offer, const Pubkey *signer) {
    Ix ix = ix_new(&PROGRAM_ID);
    ix_u8(&ix, ESCROW_REFUND);
    ix_account(&ix, signer, true, true);
    ix_account(&ix, &offer->maker_a, false, true);
    ix_account(&ix, &offer->escrow, false, true);
    ix_account(&ix, &offer->vault, false, true);
    ix_account(&ix, &TOKEN_PROGRAM_ID, false, false);
    ix_account(&ix, &SYSTEM_PROGRAM_ID, false, false);
    return ix;
}

static void assert_offer_closed(Ctx *ctx, const Offer *offer) {
    assert_account_state(ctx, &offer->escrow, &SYSTEM_PROGRAM_ID, 0, 0);
    assert_account_state(ctx, &offer->vault, &SYSTEM_PROGRAM_ID, 0, 0);
}

TEST(bench_make) {
    const Offer offer = seed_offer(ctx, token_balance);
    IxResult result = make_offer(ctx, &offer);
    const uint64_t escrow_rent = ctx_rent_exempt(ctx, sizeof(EscrowState));
    const uint64_t vault_rent = ctx_rent_exempt(ctx, sizeof(TokenAccount));
    assert_account_state(ctx, &offer.escrow, &PROGRAM_ID, escrow_rent, sizeof(EscrowState));
    assert_account_state(ctx, &offer.vault, &TOKEN_PROGRAM_ID, vault_rent, sizeof(TokenAccount));
    ASSERT_EQ(ctx_lamports(ctx, &maker), wallet_balance - escrow_rent - vault_rent);
    const EscrowState state = READ_ACCOUNT(ctx, &offer.escrow, EscrowState);
    ASSERT_KEY_EQ(&state.maker, &maker);
    ASSERT_KEY_EQ(&state.mint_a, &mint_a);
    ASSERT_KEY_EQ(&state.mint_b, &mint_b);
    ASSERT_EQ(state.amount_out, amount_out);
    ASSERT_EQ(state.bump, offer.bump);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.maker_a), token_balance - amount_in);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.vault), amount_in);
    report_cu("bench/make", result);
}

TEST(bench_take) {
    const Offer offer = seed_offer(ctx, token_balance);
    make_offer(ctx, &offer);
    const uint64_t escrow_rent = ctx_lamports(ctx, &offer.escrow);
    const uint64_t vault_rent = ctx_lamports(ctx, &offer.vault);
    Ix ix = take_instruction(&offer);
    IxResult result = PROCESS(ctx, ix);
    ASSERT_OK(result);
    assert_offer_closed(ctx, &offer);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.taker_a), amount_in);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.maker_b), amount_out);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.taker_b), token_balance - amount_out);
    ASSERT_EQ(ctx_lamports(ctx, &taker), wallet_balance + escrow_rent + vault_rent -
                                      2 * ctx_rent_exempt(ctx, sizeof(TokenAccount)));
    report_cu("bench/take", result);
}

TEST(bench_refund) {
    const Offer offer = seed_offer(ctx, token_balance);
    make_offer(ctx, &offer);
    Ix ix = refund_instruction(&offer, &maker);
    IxResult result = PROCESS(ctx, ix);
    ASSERT_OK(result);
    assert_offer_closed(ctx, &offer);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.maker_a), token_balance);
    ASSERT_EQ(ctx_lamports(ctx, &maker), wallet_balance);
    report_cu("bench/refund", result);
}

TEST(rejects_refund_by_a_different_signer) {
    const Offer offer = seed_offer(ctx, token_balance);
    make_offer(ctx, &offer);
    Ix ix = refund_instruction(&offer, &taker);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_ACCOUNT_DATA);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.vault), amount_in);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.maker_a), token_balance - amount_in);
}

TEST(rolls_back_a_take_with_insufficient_tokens) {
    const Offer offer = seed_offer(ctx, amount_out - 1);
    make_offer(ctx, &offer);
    Ix ix = take_instruction(&offer);
    ASSERT_FAILS(PROCESS(ctx, ix));
    ASSERT_EQ(ctx_lamports(ctx, &taker), wallet_balance);
    ASSERT_EQ(ctx_lamports(ctx, &offer.taker_a), 0);
    ASSERT_EQ(ctx_lamports(ctx, &offer.maker_b), 0);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.vault), amount_in);
    ASSERT_EQ(TOKEN_BALANCE(ctx, &offer.taker_b), amount_out - 1);
}

TEST(rejects_invalid_instruction_data) {
    Ix ix = ix_new(&PROGRAM_ID);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_INSTRUCTION_DATA);
    ix_u8(&ix, UINT8_MAX);
    ASSERT_ERR(PROCESS(ctx, ix), ERROR_INVALID_INSTRUCTION_DATA);
}

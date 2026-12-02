#ifndef SBPF_ESCROW_H
#define SBPF_ESCROW_H

#include <caravel/types.h>

#define ESCROW_PROGRAM_ADDRESS "22222222222222222222222222222222222222222222"
#define ESCROW_SEED "escrow"

enum { 
    ESCROW_MAKE, 
    ESCROW_TAKE, 
    ESCROW_REFUND 
};

typedef struct {
    Pubkey maker;
    Pubkey mint_a;
    Pubkey mint_b;
    uint64_t amount_out;
    uint8_t bump;
} EscrowState;

_Static_assert(sizeof(EscrowState) == 112, "upstream escrow state layout");
_Static_assert(offsetof(EscrowState, amount_out) == 96, "upstream amount offset");
_Static_assert(offsetof(EscrowState, bump) == 104, "upstream bump offset");

#endif

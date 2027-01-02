#ifndef _PC_TRIAL_TOKENS_H_
#define _PC_TRIAL_TOKENS_H_

#include "common.h"

/* a running time trial has no bonus round tokens (pc): a box drops its usual fruit in place of one, as the game's own
   boxes do for a token already taken, and the few that stand in the open aren't there */

/* what a box tells the pickup it drops to be */
#define BOX_DROPS_USUAL        (101 << 8)
#define BOX_DROPS_BRIO_TOKEN   (103 << 8)
#define BOX_DROPS_CORTEX_TOKEN (104 << 8)
#define BOX_DROPS_TAWNA_TOKEN  (105 << 8)

/* the pickups' subtypes for a token in the open */
#define BRIO_TOKEN_SUBTYPE   18
#define CORTEX_TOKEN_SUBTYPE 19
#define TAWNA_TOKEN_SUBTYPE  20

extern uint32_t TrialTokensBoxDrop(int trial_running, uint32_t drop);
extern int TrialTokensHide(int trial_running, int type, int subtype);

#endif /* _PC_TRIAL_TOKENS_H_ */

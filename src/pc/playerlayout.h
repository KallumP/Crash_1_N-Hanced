#ifndef _PC_PLAYERLAYOUT_H_
#define _PC_PLAYERLAYOUT_H_

#include "common.h"
#include "geom.h"
#include "gool.h"

/*
 * where the players are drawn on a screen with a fixed camera (pc): both in co-op, player two
 * as player one's follower (mapfollow.h), or a lone player's model. distances are in world
 * units as seen from that camera
 */
#define MAIN_MENU_PAIR_GAP   0x1A000 /* shoulder to shoulder */
/* the main menu's crash is a close-up: moved this far right, down and back, both fit waist up beside the menu */
#define MAIN_MENU_PAIR_RIGHT 0x18000
#define MAIN_MENU_PAIR_DOWN  0xC000
#define MAIN_MENU_PAIR_BACK  0x30000
/* midway between where the pair stand */
#define MAIN_MENU_LONE_MODEL_RIGHT (MAIN_MENU_PAIR_RIGHT - MAIN_MENU_PAIR_GAP / 2)
/* both on player one's pedestal: the other is behind the text, and here each missed box falls on both */
#define LEVEL_END_PAIR_GAP 0x16000
/* player two runs where a lone crash would, with player one this far ahead: cortex stays as far behind */
#define GAME_OVER_PAIR_GAP 0x24000

typedef enum {
  NO_PLAYER_LAYOUT,
  MAIN_MENU_PAIR,
  GAME_OVER_PAIR,
  LEVEL_END_PAIR,
  MAIN_MENU_LONE_MODEL /* a lone player who isn't crash: his model, where the middle of the pair would be */
} player_layout;

typedef enum {
  LONE_CRASH,
  LONE_MODEL, /* a lone player drawn as another model */
  BOTH_PLAYERS
} players_shown;

extern player_layout PlayerLayoutFor(players_shown players, int lid, int title_screen);
extern int32_t PlayerLayoutGap(player_layout layout);
extern vec PlayerLayoutShownAt(player_layout layout, vec trans);
extern int PlayerLayoutLiftsModelsToHead(player_layout layout);

extern player_layout PlayerLayoutOnScreen();
extern void PlayerLayoutTransform(gool_object *obj);

#endif /* _PC_PLAYERLAYOUT_H_ */

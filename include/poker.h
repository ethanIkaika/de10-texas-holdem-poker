#ifndef POKER_H
#define POKER_H

#include <stdbool.h>

typedef enum { SUIT_H='H', SUIT_D='D', SUIT_C='C', SUIT_S='S' } Suit;

typedef struct {
  int rank;   // 2..14 (14 = Ace)
  Suit suit;  // 'H','D','C','S'
} Card;

typedef enum {
  ST_INIT = 0,

  ST_PREFLOP,
  ST_FLOP,
  ST_TURN,
  ST_RIVER,

  ST_HANDOFF,     // anti-cheat pass screen (no info shown)
  ST_SHOWDOWN,
  ST_RESULT       // winner screen + play again Y/N
} GameState;

typedef struct {
  int bankroll[2];
  int pot;

  Card board[5];
  int board_count;

  Card hand[2][2];

  // betting per street
  int current_bet;
  int street_contrib[2];
  bool raise_used;      // only one raise per street total
  bool acted[2];        // used to end streets cleanly

  int active_player;    // 0/1

  // anti-cheat handoff
  GameState resume_state;
  int pending_next_player;

  // result
  int last_winner;        // 0/1 or -1 tie
  int last_win_amount;    // pot size when awarded
  bool last_tie;
  int last_split_each;

  GameState state;
  int round_num;

  Card deck[52];
  int deck_top;
} PokerGame;

void poker_init(PokerGame *g);
void poker_start_new_round(PokerGame *g);

// returns true if display should refresh
bool poker_step(PokerGame *g, int chip_amount, int action);

void poker_render_lcd(const PokerGame *g, char *out, int out_sz);

// convenience for 7seg
int poker_get_bankroll_active(const PokerGame *g);

#endif

#include "../include/poker.h"
#include "../include/hal.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static const Suit SUITS[4] = {SUIT_H, SUIT_D, SUIT_C, SUIT_S};

static const char* rank_str(int r, char *buf) {
  if (r >= 2 && r <= 10) { snprintf(buf, 4, "%d", r); return buf; }
  if (r == 11) return "J";
  if (r == 12) return "Q";
  if (r == 13) return "K";
  return "A";
}

static void deck_build(Card *deck) {
  int idx = 0;
  for (int s = 0; s < 4; s++) {
    for (int r = 2; r <= 14; r++) {
      deck[idx++] = (Card){ .rank=r, .suit=SUITS[s] };
    }
  }
}

static void deck_shuffle(Card *deck) {
  for (int i = 51; i > 0; i--) {
    int j = rand() % (i + 1);
    Card tmp = deck[i]; deck[i] = deck[j]; deck[j] = tmp;
  }
}

static Card deck_draw(PokerGame *g) {
  if (g->deck_top >= 52) return (Card){2, SUIT_H};
  return g->deck[g->deck_top++];
}

static void reset_street(PokerGame *g) {
  g->current_bet = 0;
  g->street_contrib[0] = 0;
  g->street_contrib[1] = 0;
  g->raise_used = false;
  g->acted[0] = false;
  g->acted[1] = false;
}

static int other_player(int p) { return p ^ 1; }

static bool can_check(const PokerGame *g, int p) {
  return (g->current_bet == 0) || (g->street_contrib[p] == g->current_bet);
}

static int to_call(const PokerGame *g, int p) {
  int need = g->current_bet - g->street_contrib[p];
  return (need < 0) ? 0 : need;
}

static bool street_complete(const PokerGame *g) {
  if (!(g->acted[0] && g->acted[1])) return false;

  if (g->current_bet == 0) return true;

  return (g->street_contrib[0] == g->current_bet &&
          g->street_contrib[1] == g->current_bet);
}

static void go_handoff(PokerGame *g, int next_player, GameState resume_state) {
  g->pending_next_player = next_player;
  g->resume_state = resume_state;
  g->state = ST_HANDOFF;
}

static void reveal_flop(PokerGame *g) {
  g->board[0] = deck_draw(g);
  g->board[1] = deck_draw(g);
  g->board[2] = deck_draw(g);
  g->board_count = 3;
}

static void reveal_turn(PokerGame *g) {
  g->board[3] = deck_draw(g);
  g->board_count = 4;
}

static void reveal_river(PokerGame *g) {
  g->board[4] = deck_draw(g);
  g->board_count = 5;
}

static void advance_street(PokerGame *g) {
  reset_street(g);
  g->active_player = 0; // simplified: P1 acts first each street

  if (g->board_count == 0) {
    reveal_flop(g);
    g->state = ST_FLOP;
  } else if (g->board_count == 3) {
    reveal_turn(g);
    g->state = ST_TURN;
  } else if (g->board_count == 4) {
    reveal_river(g);
    g->state = ST_RIVER;
  } else {
    g->state = ST_SHOWDOWN;
  }
}

/* ============================================================
   Hand Evaluation (Best 5 of 7)
   category (higher better):
   8 straight flush
   7 four-kind
   6 full house
   5 flush
   4 straight
   3 trips
   2 two pair
   1 one pair
   0 high card
   ============================================================ */

typedef struct {
  int category;
  int t[5];
} HandValue;

static int hv_cmp(const HandValue *a, const HandValue *b) {
  if (a->category != b->category) return (a->category > b->category) ? 1 : -1;
  for (int i = 0; i < 5; i++) {
    if (a->t[i] != b->t[i]) return (a->t[i] > b->t[i]) ? 1 : -1;
  }
  return 0;
}

static int find_straight_high_from_mask(unsigned mask14) {
  unsigned wheel =
    (1u << 14) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5);
  if ((mask14 & wheel) == wheel) return 5;

  for (int high = 14; high >= 5; high--) {
    unsigned run = 0;
    for (int r = high; r >= high - 4; r--) run |= (1u << r);
    if ((mask14 & run) == run) return high;
  }
  return 0;
}

static void collect_top_ranks_from_counts(const int cnt[15], int exclude_rank, int *out, int need) {
  int k = 0;
  for (int r = 14; r >= 2 && k < need; r--) {
    if (r == exclude_rank) continue;
    if (cnt[r] > 0) out[k++] = r;
  }
  while (k < need) out[k++] = 0;
}

static HandValue eval_7cards_best(const Card cards[7]) {
  int cnt[15] = {0};
  int suitcnt[4] = {0};
  unsigned rankmask = 0;
  unsigned suit_rankmask[4] = {0,0,0,0};

  for (int i = 0; i < 7; i++) {
    int r = cards[i].rank;
    cnt[r]++;
    rankmask |= (1u << r);

    int sidx = 0;
    switch (cards[i].suit) {
      case SUIT_H: sidx = 0; break;
      case SUIT_D: sidx = 1; break;
      case SUIT_C: sidx = 2; break;
      default:     sidx = 3; break; // S
    }
    suitcnt[sidx]++;
    suit_rankmask[sidx] |= (1u << r);
  }

  int flush_suit = -1;
  for (int s = 0; s < 4; s++) {
    if (suitcnt[s] >= 5) { flush_suit = s; break; }
  }

  // Straight flush
  if (flush_suit != -1) {
    int sf = find_straight_high_from_mask(suit_rankmask[flush_suit]);
    if (sf) {
      HandValue hv = {.category = 8, .t = {sf,0,0,0,0}};
      return hv;
    }
  }

  // Four of a kind
  int quad = 0;
  for (int r = 14; r >= 2; r--) {
    if (cnt[r] == 4) { quad = r; break; }
  }
  if (quad) {
    int kick[5] = {0};
    collect_top_ranks_from_counts(cnt, quad, kick, 1);
    HandValue hv = {.category = 7, .t = {quad, kick[0], 0, 0, 0}};
    return hv;
  }

  // Trips/pairs
  int trips[3] = {0,0,0};
  int pairs[4] = {0,0,0,0};
  int tcount = 0, pcount = 0;

  for (int r = 14; r >= 2; r--) {
    if (cnt[r] >= 3 && tcount < 3) trips[tcount++] = r;
    else if (cnt[r] >= 2 && pcount < 4) pairs[pcount++] = r;
  }

  // Full house
  if (tcount >= 1) {
    int trip = trips[0];
    int pair = 0;
    for (int i = 0; i < pcount; i++) {
      if (pairs[i] != trip) { pair = pairs[i]; break; }
    }
    if (!pair && tcount >= 2) pair = trips[1];
    if (pair) {
      HandValue hv = {.category = 6, .t = {trip, pair, 0, 0, 0}};
      return hv;
    }
  }

  // Flush
  if (flush_suit != -1) {
    int top5[5] = {0,0,0,0,0};
    int k = 0;
    for (int r = 14; r >= 2 && k < 5; r--) {
      if (suit_rankmask[flush_suit] & (1u << r)) top5[k++] = r;
    }
    HandValue hv = {.category = 5, .t = {top5[0], top5[1], top5[2], top5[3], top5[4]}};
    return hv;
  }

  // Straight
  {
    int st = find_straight_high_from_mask(rankmask);
    if (st) {
      HandValue hv = {.category = 4, .t = {st,0,0,0,0}};
      return hv;
    }
  }

  // Trips
  if (tcount >= 1) {
    int trip = trips[0];
    int kick[5] = {0};
    collect_top_ranks_from_counts(cnt, trip, kick, 2);
    HandValue hv = {.category = 3, .t = {trip, kick[0], kick[1], 0, 0}};
    return hv;
  }

  // Two pair
  if (pcount >= 2) {
    int p1 = pairs[0];
    int p2 = pairs[1];
    int kicker = 0;
    for (int r = 14; r >= 2; r--) {
      if (r == p1 || r == p2) continue;
      if (cnt[r] > 0) { kicker = r; break; }
    }
    HandValue hv = {.category = 2, .t = {p1, p2, kicker, 0, 0}};
    return hv;
  }

  // One pair
  if (pcount >= 1) {
    int pr = pairs[0];
    int kick[5] = {0};
    collect_top_ranks_from_counts(cnt, pr, kick, 3);
    HandValue hv = {.category = 1, .t = {pr, kick[0], kick[1], kick[2], 0}};
    return hv;
  }

  // High card
  {
    int top5[5] = {0,0,0,0,0};
    int k = 0;
    for (int r = 14; r >= 2 && k < 5; r--) {
      if (cnt[r] > 0) top5[k++] = r;
    }
    HandValue hv = {.category = 0, .t = {top5[0], top5[1], top5[2], top5[3], top5[4]}};
    return hv;
  }
}

static void do_showdown(PokerGame *g) {
  Card p0[7] = {
    g->hand[0][0], g->hand[0][1],
    g->board[0], g->board[1], g->board[2], g->board[3], g->board[4]
  };
  Card p1[7] = {
    g->hand[1][0], g->hand[1][1],
    g->board[0], g->board[1], g->board[2], g->board[3], g->board[4]
  };

  HandValue hv0 = eval_7cards_best(p0);
  HandValue hv1 = eval_7cards_best(p1);
  int cmp = hv_cmp(&hv0, &hv1);

  g->last_win_amount = g->pot;
  g->last_tie = false;
  g->last_split_each = 0;

  if (cmp > 0) {
    g->last_winner = 0;
    g->bankroll[0] += g->pot;
    g->pot = 0;
    g->state = ST_RESULT;
    return;
  }
  if (cmp < 0) {
    g->last_winner = 1;
    g->bankroll[1] += g->pot;
    g->pot = 0;
    g->state = ST_RESULT;
    return;
  }

  // tie
  g->last_winner = -1;
  g->last_tie = true;

  int each = g->pot / 2;
  int rem  = g->pot % 2;
  g->bankroll[0] += each + rem;
  g->bankroll[1] += each;

  g->last_split_each = each;
  g->pot = 0;
  g->state = ST_RESULT;
}

/* ============================================================
   Main game step
   ============================================================ */

#include <time.h>   // add at the top of poker.c

void poker_init(PokerGame *g) {
  memset(g, 0, sizeof(*g));
  g->bankroll[0] = 1000;
  g->bankroll[1] = 1000;
  g->round_num = 0;
  g->state = ST_INIT;

  // Seed RNG once so every run is different
  srand((unsigned)time(NULL));
}


void poker_start_new_round(PokerGame *g) {
  g->round_num++;
  g->pot = 0;
  g->board_count = 0;

  deck_build(g->deck);
  deck_shuffle(g->deck);
  g->deck_top = 0;

  g->hand[0][0] = deck_draw(g);
  g->hand[1][0] = deck_draw(g);
  g->hand[0][1] = deck_draw(g);
  g->hand[1][1] = deck_draw(g);

  reset_street(g);
  g->active_player = 0;
  g->state = ST_PREFLOP;
}

bool poker_step(PokerGame *g, int chip_amount, int action) {
  if (g->state == ST_INIT) {
    poker_start_new_round(g);
    return true;
  }

  if (g->state == ST_HANDOFF) {
    if (action == ACT_PASS_TURN) {
      g->active_player = g->pending_next_player;
      g->state = g->resume_state;
      return true;
    }
    return false;
  }

  if (g->state == ST_SHOWDOWN) {
    do_showdown(g);
    return true;
  }

  if (g->state == ST_RESULT) {
    if (action == ACT_YES) {
      poker_start_new_round(g);
      return true;
    }
    if (action == ACT_NO) {
      return false;
    }
    return false;
  }

  int p = g->active_player;
  int o = other_player(p);

  bool committed = false;

  // fold -> opponent wins immediately
  if (action == ACT_FOLD) {
    g->last_winner = o;
    g->last_win_amount = g->pot;
    g->last_tie = false;
    g->last_split_each = 0;

    g->bankroll[o] += g->pot;
    g->pot = 0;
    g->state = ST_RESULT;
    return true;
  }

  if (action == ACT_CHECK) {
    if (!can_check(g, p)) return false;
    if (g->current_bet > 0 && to_call(g, p) > 0) return false;

    g->acted[p] = true;
    committed = true;
  }

  if (action == ACT_BET_CALL) {
    if (g->current_bet == 0) {
      if (chip_amount <= 0) return false;
      if (chip_amount > g->bankroll[p]) return false;

      g->bankroll[p] -= chip_amount;
      g->street_contrib[p] += chip_amount;
      g->pot += chip_amount;

      g->current_bet = g->street_contrib[p];
      g->acted[p] = true;
      committed = true;
    } else {
      int need = to_call(g, p);
      if (need <= 0) return false;
      if (need > g->bankroll[p]) return false;

      g->bankroll[p] -= need;
      g->street_contrib[p] += need;
      g->pot += need;

      g->acted[p] = true;
      committed = true;
    }
  }

  if (action == ACT_RAISE) {
    if (g->current_bet == 0) return false;
    if (g->raise_used) return false;
    if (chip_amount <= 0) return false;

    int need = to_call(g, p);
    int total = need + chip_amount;
    if (total > g->bankroll[p]) return false;

    g->bankroll[p] -= total;
    g->street_contrib[p] += total;
    g->pot += total;

    g->current_bet = g->street_contrib[p];
    g->raise_used = true;

    g->acted[p] = true;
    g->acted[o] = false;   // opponent must respond again
    committed = true;
  }

  if (!committed) return false;

  // After action: if street complete -> advance street (or showdown), then pass
  if (street_complete(g)) {
    advance_street(g);

    if (g->state == ST_SHOWDOWN) {
      do_showdown(g);
      return true;
    }

    // pass to whoever is active at the next street start
    go_handoff(g, g->active_player, g->state);
    return true;
  }

  // otherwise pass to opponent on same street
  go_handoff(g, o, g->state);
  return true;
}

static void format_board(const PokerGame *g, char *out, int out_sz) {
  char tmp[128] = {0};
  strncat(tmp, "B:", sizeof(tmp)-1);

  for (int i = 0; i < 5; i++) {
    if (i < g->board_count) {
      char rb[4];
      const char *rr = rank_str(g->board[i].rank, rb);
      char piece[16];
      snprintf(piece, sizeof(piece), " %s%c", rr, (char)g->board[i].suit);
      strncat(tmp, piece, sizeof(tmp)-strlen(tmp)-1);
    } else {
      strncat(tmp, " --", sizeof(tmp)-strlen(tmp)-1);
    }
  }

  strncpy(out, tmp, out_sz-1);
  out[out_sz-1] = '\0';
}

void poker_render_lcd(const PokerGame *g, char *out, int out_sz) {
  if (g->state == ST_HANDOFF) {
    snprintf(out, out_sz,
      "PASS TO NEXT PLAYER\n"
      "Press PASS to continue\n");
    return;
  }

  if (g->state == ST_RESULT) {
    if (g->last_tie) {
      snprintf(out, out_sz,
        "Tie! Split $%d each\n"
        "Play again? (y/n)\n",
        g->last_split_each);
    } else {
      snprintf(out, out_sz,
        "Player %d wins $%d\n"
        "Play again? (y/n)\n",
        g->last_winner + 1, g->last_win_amount);
    }
    return;
  }

  const char *st =
    (g->state == ST_PREFLOP) ? "PRE" :
    (g->state == ST_FLOP)    ? "FLOP" :
    (g->state == ST_TURN)    ? "TURN" :
    (g->state == ST_RIVER)   ? "RIVER" :
    (g->state == ST_SHOWDOWN)? "SHOW" : "INIT";

  char board_line[128];
  format_board(g, board_line, (int)sizeof(board_line));

  const Card *h0 = &g->hand[g->active_player][0];
  const Card *h1 = &g->hand[g->active_player][1];
  char a[4], b[4];
  const char *hr0 = rank_str(h0->rank, a);
  const char *hr1 = rank_str(h1->rank, b);

  snprintf(out, out_sz,
    "R%d %s Pot:$%d\n"
    "P1:$%d P2:$%d\n"
    "%s\n"
    "P%d:%s%c %s%c Bet:$%d\n",
    g->round_num, st, g->pot,
    g->bankroll[0], g->bankroll[1],
    board_line,
    g->active_player + 1, hr0, (char)h0->suit, hr1, (char)h1->suit,
    g->current_bet
  );
}

int poker_get_bankroll_active(const PokerGame *g) {
  return g->bankroll[g->active_player];
}

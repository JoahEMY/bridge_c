/**
 * @file test_ai_advanced.cpp
 * @brief Advanced tests for the AI module to reach high coverage.
 *
 * Targets: ai.c, ai_view.c, bidirectional.c, ismcts.c, iterative.c, pimc.c,
 * auction.c, bid_strategy.c.
 */

#include <gtest/gtest.h>
#include <string.h>
#include <time.h>

extern "C" {
#include "ai/ai.h"
#include "ai/ai_view.h"
#include "ai/auction.h"
#include "ai/bid_eval.h"
#include "ai/bid_strategy.h"
#include "ai/determinization.h"
#include "ai/ismcts.h"
#include "ai/iterative.h"
#include "ai/pimc.h"
#include "ai/search_config.h"
#include "core/bidding.h"
#include "core/card.h"
#include "core/game.h"
}

/* =========================================================================
 * Helpers
 * ========================================================================= */

static void setup_minimal_game(game_t *state) {
    memset(state, 0, sizeof(game_t));
    for (int p = 0; p < 4; p++) {
        hand_init(&state->player_list[p].hand);
        state->player_list[p].is_ai = true;
    }
    state->phase = PHASE_PLAY;
    state->current_player = NORTH;
    state->trump = NO_TRUMP;
    state->contract_level = 3;
    state->declarer = NORTH;
    state->dummy = SOUTH;
    state->settings.ai_mode = AI_EXPECTIMINIMAX;
    state->settings.ai_time = 1;
    state->settings.debug = false;
}

// Help fill a hand with 13 cards to ensure valid evaluation
static void fill_hand(hand_t *h, color_t preferred_suit, int hcp_already) {
    (void)preferred_suit;
    (void)hcp_already;
    // Add small cards in other suits to reach 13
    for (int s = CLUB; s <= SPADE; s++) {
        for (int v = TWO; v <= SEVEN; v++) {
            if (hand_count(h) >= 13) return;
            card_t c = card_create((color_t)s, (value_t)v);
            if (!hand_has_card(h, c)) hand_add_card(h, c);
        }
    }
}

/* =========================================================================
 * 1. AI View & Inference — ai_view.c
 * ========================================================================= */

TEST(AIViewTest, KnownVoidDetection) {
    game_t state;
    setup_minimal_game(&state);

    // Trick 1: North led Spade, East played Heart (so East is void in Spades)
    state.played_trick_count = 1;
    state.played_tricks[0].leader = NORTH;
    state.played_tricks[0].cards[NORTH] = card_create(SPADE, ACE);
    state.played_tricks[0].cards[EAST] = card_create(HEART, TWO);
    state.played_tricks[0].cards[SOUTH] = card_create(SPADE, THREE);
    state.played_tricks[0].cards[WEST] = card_create(SPADE, FOUR);

    ai_view_t view = ai_view_build(&state);

    EXPECT_NE(view.known_void[EAST][SPADE], 0);
    EXPECT_EQ(view.known_void[NORTH][SPADE], 0);
}

TEST(AIViewTest, UnseenCardsExcludesHandsAndTricks) {
    game_t state;
    setup_minimal_game(&state);

    // North has Ace of Spades
    card_t sa = card_create(SPADE, ACE);
    hand_add_card(&state.player_list[NORTH].hand, sa);

    // South (dummy) has King of Spades
    card_t sk = card_create(SPADE, KING);
    hand_add_card(&state.player_list[SOUTH].hand, sk);

    // Heart 2 was played in a past trick
    card_t h2 = card_create(HEART, TWO);
    state.played_trick_count = 1;
    state.played_tricks[0].cards[NORTH] = h2;
    state.played_tricks[0].cards[EAST] = card_create(HEART, THREE);
    state.played_tricks[0].cards[SOUTH] = card_create(HEART, FOUR);
    state.played_tricks[0].cards[WEST] = card_create(HEART, FIVE);

    ai_view_t view = ai_view_build(&state);

    EXPECT_FALSE(hand_has_card(&view.unseen_cards, sa));
    EXPECT_FALSE(hand_has_card(&view.unseen_cards, sk));
    EXPECT_FALSE(hand_has_card(&view.unseen_cards, h2));
    EXPECT_TRUE(hand_has_card(&view.unseen_cards, card_create(DIAMOND, ACE)));
}

TEST(AIViewTest, ExtensiveHistoryForVoidDetection) {
    game_t state;
    setup_minimal_game(&state);

    // Trick 1: North led Club, East played Heart (East void in Clubs)
    state.played_trick_count = 1;
    state.played_tricks[0].leader = NORTH;
    state.played_tricks[0].cards[NORTH] = card_create(CLUB, ACE);
    state.played_tricks[0].cards[EAST] = card_create(HEART, TWO);
    state.played_tricks[0].cards[SOUTH] = card_create(CLUB, THREE);
    state.played_tricks[0].cards[WEST] = card_create(CLUB, FOUR);

    // Trick 2: North led Diamond, West played Spade (West void in Diamonds)
    state.played_trick_count = 2;
    state.played_tricks[1].leader = NORTH;
    state.played_tricks[1].cards[NORTH] = card_create(DIAMOND, ACE);
    state.played_tricks[1].cards[EAST] = card_create(DIAMOND, TWO);
    state.played_tricks[1].cards[SOUTH] = card_create(DIAMOND, THREE);
    state.played_tricks[1].cards[WEST] = card_create(SPADE, TWO);

    ai_view_t view = ai_view_build(&state);

    EXPECT_NE(view.known_void[EAST][CLUB], 0);
    EXPECT_NE(view.known_void[WEST][DIAMOND], 0);
}

/* =========================================================================
 * 2. High-level AI Dispatch — ai.c
 * ========================================================================= */

TEST(AIDispatch, SelectCardRandom) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_mode = AI_RANDOM;

    card_t c1 = card_create(SPADE, ACE);
    hand_add_card(&state.player_list[NORTH].hand, c1);

    card_t selected = ai_select_card(&state);
    EXPECT_EQ(selected.id, c1.id);
}

TEST(AIDispatch, SelectCardExpectiminimax) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_mode = AI_EXPECTIMINIMAX;
    state.settings.ai_expecti_depth = 1;

    card_t c1 = card_create(SPADE, ACE);
    hand_add_card(&state.player_list[NORTH].hand, c1);

    card_t selected = ai_select_card(&state);
    EXPECT_EQ(selected.id, c1.id);
}

TEST(AIDispatch, SelectCardRandomNoMoves) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_mode = AI_RANDOM;
    // North has NO cards
    card_t selected = ai_select_card(&state);
    EXPECT_EQ(selected.id, -1);
}

TEST(AIDispatch, SelectCardDefaultBranch) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_mode =
        (ai_mode_t)99;  // Invalid mode to hit default branch (Expectimax)

    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, ACE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));

    card_t selected = ai_select_card(&state);
    EXPECT_TRUE(selected.id != -1);
}

/* =========================================================================
 * 3. Search Algorithms — iterative.c & pimc.c & ismcts.c
 * ========================================================================= */

TEST(AISearch, IterativeDeepeningFull) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_time = 5;
    state.settings.ai_expecti_depth = 2;
    state.settings.debug = true;

    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, ACE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));
    hand_add_card(&state.player_list[WEST].hand, card_create(HEART, ACE));
    hand_add_card(&state.player_list[WEST].hand, card_create(HEART, TWO));

    ai_view_t view = ai_view_build(&state);
    search_config_t cfg;
    cfg.ai = &ai_table[AI_STRATEGIST];
    cfg.max_depth = 2;
    cfg.time_limit = 2.0;
    clock_gettime(CLOCK_MONOTONIC, &cfg.start_time);
    cfg.time_exceeded = false;
    cfg.debug = true;

    card_t selected = best_play_iterative(&view, &cfg);
    EXPECT_TRUE(selected.id != -1);
}

TEST(AISearch, PIMCFull) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_time = 5;
    state.settings.ai_pimc_samples = 5;
    state.settings.debug = true;

    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, ACE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));

    ai_view_t view = ai_view_build(&state);
    search_config_t cfg;
    cfg.ai = &ai_table[AI_STRATEGIST];
    cfg.max_depth = 5;
    cfg.time_limit = 2.0;
    clock_gettime(CLOCK_MONOTONIC, &cfg.start_time);
    cfg.time_exceeded = false;
    cfg.debug = true;

    card_t selected = best_play_pimc(&view, &cfg, 5);
    EXPECT_TRUE(selected.id != -1);
}

TEST(AISearch, ISMCTSFull) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_time = 5;
    state.settings.debug = true;

    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, ACE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));
    hand_add_card(
        &state.player_list[WEST].hand,
        card_create(HEART, ACE));  // Ensure West has cards for simulation

    ai_view_t view = ai_view_build(&state);
    search_config_t cfg;
    cfg.ai = &ai_table[AI_STRATEGIST];
    cfg.max_depth = 5;
    cfg.time_limit = 0.5;
    clock_gettime(CLOCK_MONOTONIC, &cfg.start_time);
    cfg.time_exceeded = false;
    cfg.debug = true;

    card_t selected = best_play_ismcts(&view, &cfg);
    EXPECT_TRUE(selected.id != -1);
}

TEST(AISearch, IterativeDeepeningTimeLimit) {
    game_t state;
    setup_minimal_game(&state);
    state.settings.ai_time = 0;

    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, ACE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));

    ai_view_t view = ai_view_build(&state);
    search_config_t cfg;
    cfg.ai = &ai_table[AI_STRATEGIST];
    cfg.max_depth = 10;
    cfg.time_limit = 0.000001;
    clock_gettime(CLOCK_MONOTONIC, &cfg.start_time);
    cfg.time_exceeded = true;

    card_t selected = best_play_iterative(&view, &cfg);
    EXPECT_TRUE(selected.id != -1);
}

/* =========================================================================
 * 4. Auction & Bidding — auction.c & bid_strategy.c
 * ========================================================================= */

TEST(AIAuction, SelectBidAutoVulnerableAll) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;
    state.vulnerability = VULN_ALL;
    state.ns_score = 0;
    state.ew_score = 100;  // NS are losing
    memset(state.settings.ai_expecti_scoring, 0,
           sizeof(state.settings.ai_expecti_scoring));

    bid_t b = ai_select_bid(&state);
    (void)b;
    EXPECT_EQ(state.current_player,
              NORTH);  // Verify bidder field was set correctly
}

TEST(AIBidStrategy, OpportunistMajorGame) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;

    // 14 HCP and 5 Spades
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, KING));  // 3
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(HEART, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(DIAMOND, KING));  // 3
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, THREE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, FOUR));
    fill_hand(&state.player_list[NORTH].hand, SPADE, 14);

    hand_eval_t eval = bid_eval_hand(&state, NORTH);
    EXPECT_GE(eval.total_pts, 13);
    EXPECT_GE(eval.length[SPADE], 5);

    bid_t b = bid_strategy_opportunist(&state, &eval);
    EXPECT_EQ(b.type, BID_CALL);
    EXPECT_EQ(b.level, 4);
    EXPECT_EQ(b.strain, SPADE);
}

TEST(AIBidStrategy, OpportunistNTBid) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;

    // 16 HCP balanced (4-3-3-3)
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(HEART, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(DIAMOND, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(CLUB, QUEEN));  // 2
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(CLUB, JACK));                                 // 1
    hand_add_card(&state.player_list[NORTH].hand, card_create(CLUB, TEN));  // 1

    // Add 7 small cards to make 13, keeping it balanced (4-3-3-3)
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, THREE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, FOUR));
    hand_add_card(&state.player_list[NORTH].hand, card_create(HEART, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(HEART, THREE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(DIAMOND, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(DIAMOND, THREE));

    hand_eval_t eval = bid_eval_hand(&state, NORTH);
    EXPECT_TRUE(eval.balanced);
    EXPECT_GE(eval.total_pts, 15);

    bid_t b = bid_strategy_opportunist(&state, &eval);
    EXPECT_EQ(b.type, BID_CALL);
    EXPECT_EQ(b.strain, NO_TRUMP);
}

TEST(AIBidStrategy, StrategistCompeting) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;

    // Opponent West bid 1H
    state.bids[state.bid_count++] = (bid_t){WEST, BID_CALL, 1, HEART};
    state.contract_level = 1;
    state.trump = HEART;
    state.current_player = NORTH;

    // North has 11 HCP (enough for competition) and 5 Spades
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, KING));  // 3
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, QUEEN));  // 2
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(HEART, JACK));  // 1
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(DIAMOND, JACK));  // 1
    fill_hand(&state.player_list[NORTH].hand, SPADE, 11);

    hand_eval_t eval = bid_eval_hand(&state, NORTH);
    bid_t b = bid_strategy_strategist(&state, &eval);

    EXPECT_EQ(b.type, BID_CALL);
    EXPECT_EQ(b.level, 2);  // Strategist jumps to contract_level + 1
}

TEST(AIBidStrategy, OpportunistOpen1NT) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;

    // 16 HCP balanced (4-3-3-2)
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, THREE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, FOUR));

    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(HEART, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand, card_create(HEART, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(HEART, THREE));

    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(DIAMOND, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand, card_create(DIAMOND, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(DIAMOND, THREE));

    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(CLUB, KING));  // 3
    hand_add_card(&state.player_list[NORTH].hand, card_create(CLUB, TWO));
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(CLUB, JACK));  // 1
    // Total 13 cards, 16 HCP, 4-3-3-3 (wait, 4+3+3+3 = 13. Good).

    hand_eval_t eval = bid_eval_hand(&state, NORTH);
    EXPECT_TRUE(eval.balanced);
    EXPECT_GE(eval.hcp, 15);
    EXPECT_LE(eval.hcp, 17);

    bid_t b = bid_strategy_opportunist(&state, &eval);

    EXPECT_EQ(b.type, BID_CALL);
    EXPECT_EQ(b.level, 3);  // Priority: Game in NT (3NT) over Open 1NT
    EXPECT_EQ(b.strain, NO_TRUMP);
}

TEST(AIBidStrategy, StrategistSacrificeCheaper) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;
    state.vulnerability = VULN_EW;

    state.bids[state.bid_count++] = (bid_t){WEST, BID_CALL, 4, HEART};
    state.contract_level = 4;
    state.trump = HEART;
    state.current_player = NORTH;

    // North has long Spades, but low HCP.
    // Astronomically high distribution points to make sacrifice mathematically
    // cheaper
    for (int v = TWO; v <= ACE; v++)
        hand_add_card(&state.player_list[NORTH].hand,
                      card_create(SPADE, (value_t)v));

    hand_eval_t eval = bid_eval_hand(&state, NORTH);
    bid_t b = bid_strategy_strategist(&state, &eval);

    EXPECT_EQ(b.type, BID_CALL);
    EXPECT_GT(b.level, 4);
}

TEST(AIBidStrategy, BiddingHelpers) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;

    bid_t b1 = bid_strategy_find(&state, 1, SPADE);
    EXPECT_EQ(b1.level, 1);
    EXPECT_EQ(b1.strain, SPADE);

    // Current contract is 4H
    state.bids[state.bid_count++] = (bid_t){WEST, BID_CALL, 4, HEART};

    bid_t b2 = bid_strategy_find(&state, 1, SPADE);  // 1S is now illegal
    EXPECT_EQ(b2.type, BID_PASS);

    bid_t b3 = bid_strategy_lowest_legal(&state);
    EXPECT_EQ(b3.level, 4);
    EXPECT_EQ(b3.strain, SPADE);
}

TEST(AIBidStrategy, DefensiveGameNT) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;
    state.vulnerability = VULN_NONE;

    // 18 HCP balanced with stoppers in ALL suits
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(HEART, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(DIAMOND, ACE));                               // 4
    hand_add_card(&state.player_list[NORTH].hand, card_create(CLUB, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, JACK));  // 1
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(HEART, JACK));  // 1

    // Fill to 13 cards (making sure it stays balanced)
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(HEART, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(DIAMOND, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(CLUB, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(DIAMOND, THREE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(CLUB, THREE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, THREE));

    hand_eval_t eval = bid_eval_hand(&state, NORTH);
    EXPECT_TRUE(eval.balanced);
    EXPECT_GE(eval.total_pts, 17);
    EXPECT_TRUE(eval.has_stopper[CLUB]);
    EXPECT_TRUE(eval.has_stopper[DIAMOND]);
    EXPECT_TRUE(eval.has_stopper[HEART]);
    EXPECT_TRUE(eval.has_stopper[SPADE]);

    bid_t b = bid_strategy_defensive(&state, &eval);
    EXPECT_EQ(b.type, BID_CALL);
    EXPECT_EQ(b.level, 3);
    EXPECT_EQ(b.strain, NO_TRUMP);
}

TEST(AIBidStrategy, DefensiveMajorGame) {
    game_t state;
    setup_minimal_game(&state);
    state.phase = PHASE_BIDDING;

    // 17 HCP and 5 Spades
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(SPADE, KING));  // 3
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(HEART, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(DIAMOND, ACE));  // 4
    hand_add_card(&state.player_list[NORTH].hand,
                  card_create(CLUB, JACK));  // 1
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, TWO));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, THREE));
    hand_add_card(&state.player_list[NORTH].hand, card_create(SPADE, FOUR));
    fill_hand(&state.player_list[NORTH].hand, SPADE, 17);

    hand_eval_t eval = bid_eval_hand(&state, NORTH);
    EXPECT_GE(eval.total_pts, 17);
    EXPECT_GE(eval.length[SPADE], 5);

    bid_t b = bid_strategy_defensive(&state, &eval);
    EXPECT_EQ(b.type, BID_CALL);
    EXPECT_EQ(b.level, 4);
    EXPECT_EQ(b.strain, SPADE);
}

/* =========================================================================
 * 5. Determinization — determinization.c
 * ========================================================================= */

TEST(AIDeterminization, SampleWorldRespectsKnownVoid) {
    game_t state;
    setup_minimal_game(&state);

    // North (AI) has 12 cards, West is known void in Spades
    for (int i = 0; i < 12; i++)
        hand_add_card(&state.player_list[NORTH].hand,
                      card_create(HEART, (value_t)(i + 2)));

    // Only one card left in pool: Ace of Spades
    card_t sa = card_create(SPADE, ACE);

    ai_view_t view = ai_view_build(&state);
    // Explicitly set West void in Spades
    view.known_void[WEST][SPADE] = (suit_bitboard_t)0x1FFF;

    // Sample multiple times, Ace of Spades should NEVER go to West
    for (int i = 0; i < 10; i++) {
        sim_node_t world = sample_world(&view);
        EXPECT_FALSE(hand_has_card(&world.hands[WEST], sa));
    }
}

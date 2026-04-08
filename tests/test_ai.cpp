/**
 * @file test_ai.cpp
 * @brief Comprehensive tests for the AI module (F29-F37).
 *
 * Covers: HCP evaluation, stopper detection, hand evaluation, auction
 * inference, heuristic selection, node-type classification, legal-move
 * generation, card application, all three heuristic functions, and the
 * core ExpectiMinimax search.
 */

#include <float.h>
#include <gtest/gtest.h>
#include <string.h>
#include <time.h>

extern "C" {
#include "ai/ai_view.h"
#include "ai/bid_eval.h"
#include "ai/bid_strategy.h"
#include "ai/defensive.h"
#include "ai/expectiminimax.h"
#include "ai/heuristic.h"
#include "ai/opportunist.h"
#include "ai/search_config.h"
#include "ai/strategist.h"
#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
}

/* =========================================================================
 * Helpers
 * ========================================================================= */

static trick_t make_empty_trick() {
    trick_t t;
    for (int p = 0; p < 4; p++) {
        t.cards[p].id = -1;
        t.cards[p].color = CLUB;
        t.cards[p].value = TWO;
    }
    t.leader = NORTH;
    t.winner = NORTH;
    return t;
}

static sim_node_t make_empty_node() {
    sim_node_t node;
    memset(&node, 0, sizeof(node));
    for (int p = 0; p < 4; p++) hand_init(&node.hands[p]);
    node.current_trick = make_empty_trick();
    node.current_player = NORTH;
    node.tricks_ns = 0;
    node.tricks_ew = 0;
    return node;
}

static search_context_t make_ctx(color_t trump, int level, direction_t declarer,
                                 vulnerability_t vul) {
    search_context_t ctx;
    ctx.trump = trump;
    ctx.contract_level = level;
    ctx.declarer = declarer;
    ctx.vulnerability = vul;
    return ctx;
}

static search_config_t make_cfg(int heuristic_idx, int depth) {
    search_config_t cfg;
    cfg.ai = &ai_table[heuristic_idx];
    cfg.max_depth = depth;
    cfg.time_limit = 30.0;
    clock_gettime(CLOCK_MONOTONIC, &cfg.start_time);
    cfg.time_exceeded = false;
    cfg.debug = false;
    return cfg;
}

/* =========================================================================
 * 1. HCP Evaluation — bid_eval_suit_hcp
 * ========================================================================= */

TEST(BidEvalHCP, AceAloneGivesFourPoints) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    suits[CLUB] = (suit_bitboard_t)(1u << (ACE - 2));
    EXPECT_EQ(bid_eval_suit_hcp(suits, CLUB), 4);
}

TEST(BidEvalHCP, KingGivesThreePoints) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    suits[HEART] = (suit_bitboard_t)(1u << (KING - 2));
    EXPECT_EQ(bid_eval_suit_hcp(suits, HEART), 3);
}

TEST(BidEvalHCP, QueenGivesTwoPoints) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    suits[SPADE] = (suit_bitboard_t)(1u << (QUEEN - 2));
    EXPECT_EQ(bid_eval_suit_hcp(suits, SPADE), 2);
}

TEST(BidEvalHCP, JackGivesOnePoint) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    suits[DIAMOND] = (suit_bitboard_t)(1u << (JACK - 2));
    EXPECT_EQ(bid_eval_suit_hcp(suits, DIAMOND), 1);
}

TEST(BidEvalHCP, AKQJGivesTenPoints) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    suits[SPADE] = (suit_bitboard_t)((1u << (ACE - 2)) | (1u << (KING - 2)) |
                                     (1u << (QUEEN - 2)) | (1u << (JACK - 2)));
    EXPECT_EQ(bid_eval_suit_hcp(suits, SPADE), 10);
}

TEST(BidEvalHCP, EmptySuitGivesZero) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    EXPECT_EQ(bid_eval_suit_hcp(suits, CLUB), 0);
}

TEST(BidEvalHCP, SmallCardsOnlyGivesZero) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    /* Bits 0-3: TWO, THREE, FOUR, FIVE — no honours */
    suits[CLUB] = (suit_bitboard_t)0x0F;
    EXPECT_EQ(bid_eval_suit_hcp(suits, CLUB), 0);
}

/* =========================================================================
 * 2. Stopper Detection — bid_eval_has_stopper
 * ========================================================================= */

TEST(BidEvalStopper, AceAloneIsStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    suits[CLUB] = (suit_bitboard_t)(1u << (ACE - 2));
    EXPECT_TRUE(bid_eval_has_stopper(suits, CLUB, 1));
}

TEST(BidEvalStopper, KingWithSecondCardIsStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    /* Kx: King + one low card */
    suits[HEART] = (suit_bitboard_t)((1u << (KING - 2)) | (1u << (TWO - 2)));
    EXPECT_TRUE(bid_eval_has_stopper(suits, HEART, 2));
}

TEST(BidEvalStopper, KingAloneIsNotStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    suits[HEART] = (suit_bitboard_t)(1u << (KING - 2));
    EXPECT_FALSE(bid_eval_has_stopper(suits, HEART, 1));
}

TEST(BidEvalStopper, QueenWithTwoOthersIsStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    /* Qxx: Queen + two low cards (length = 3) */
    suits[SPADE] = (suit_bitboard_t)((1u << (QUEEN - 2)) | (1u << (TWO - 2)) |
                                     (1u << (THREE - 2)));
    EXPECT_TRUE(bid_eval_has_stopper(suits, SPADE, 3));
}

TEST(BidEvalStopper, QueenWithOneOtherIsNotStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    /* Qx: Queen + one other (length = 2) — not enough */
    suits[SPADE] = (suit_bitboard_t)((1u << (QUEEN - 2)) | (1u << (TWO - 2)));
    EXPECT_FALSE(bid_eval_has_stopper(suits, SPADE, 2));
}

TEST(BidEvalStopper, JackWithThreeOthersIsStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    /* Jxxx: Jack + three low cards (length = 4) */
    suits[DIAMOND] =
        (suit_bitboard_t)((1u << (JACK - 2)) | (1u << (TWO - 2)) |
                          (1u << (THREE - 2)) | (1u << (FOUR - 2)));
    EXPECT_TRUE(bid_eval_has_stopper(suits, DIAMOND, 4));
}

TEST(BidEvalStopper, JackWithTwoOthersIsNotStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    /* Jxx: Jack + two others (length = 3) — not enough */
    suits[DIAMOND] = (suit_bitboard_t)((1u << (JACK - 2)) | (1u << (TWO - 2)) |
                                       (1u << (THREE - 2)));
    EXPECT_FALSE(bid_eval_has_stopper(suits, DIAMOND, 3));
}

TEST(BidEvalStopper, EmptyHandIsNotStopper) {
    suit_bitboard_t suits[4] = {0, 0, 0, 0};
    EXPECT_FALSE(bid_eval_has_stopper(suits, CLUB, 0));
}

/* =========================================================================
 * 3. Full Hand Evaluation — bid_eval_hand
 * ========================================================================= */

class HandEvalTest : public ::testing::Test {
   protected:
    game_t state;

    void SetUp() override {
        memset(&state, 0, sizeof(state));
        for (int p = 0; p < 4; p++) hand_init(&state.player_list[p].hand);
    }

    void add(direction_t player, color_t color, value_t value) {
        hand_add_card(&state.player_list[player].hand,
                      card_create(color, value));
    }
};

TEST_F(HandEvalTest, AceKingQueenJackGivesTenHCP) {
    add(NORTH, SPADE, ACE);
    add(NORTH, SPADE, KING);
    add(NORTH, SPADE, QUEEN);
    add(NORTH, SPADE, JACK);
    hand_eval_t e = bid_eval_hand(&state, NORTH);
    EXPECT_EQ(e.hcp, 10);
}

TEST_F(HandEvalTest, SingletonGivesCorrectDistributionPoints) {
    /* North has only the club king — 3 voids + 1 singleton */
    add(NORTH, CLUB, KING);
    hand_eval_t e = bid_eval_hand(&state, NORTH);
    /* 3 voids × 3 + 1 singleton × 2 = 11 dist pts */
    EXPECT_EQ(e.dist_pts, 11);
}

TEST_F(HandEvalTest, DoubletonGivesOneDistributionPoint) {
    /* North has exactly two spades, three each of remaining suits */
    add(NORTH, SPADE, TWO);
    add(NORTH, SPADE, THREE);
    add(NORTH, HEART, FOUR);
    add(NORTH, HEART, FIVE);
    add(NORTH, HEART, SIX);
    add(NORTH, DIAMOND, SEVEN);
    add(NORTH, DIAMOND, EIGHT);
    add(NORTH, DIAMOND, NINE);
    add(NORTH, CLUB, TEN);
    add(NORTH, CLUB, JACK);
    add(NORTH, CLUB, QUEEN);
    hand_eval_t e = bid_eval_hand(&state, NORTH);
    /* Doubleton in spades: +1 dist pt. No voids/singletons. */
    EXPECT_EQ(e.dist_pts, 1);
}

TEST_F(HandEvalTest, BalancedHandIs4333) {
    /* 4-3-3-3 distribution */
    add(NORTH, SPADE, ACE);
    add(NORTH, SPADE, TWO);
    add(NORTH, SPADE, THREE);
    add(NORTH, SPADE, FOUR);
    add(NORTH, HEART, FIVE);
    add(NORTH, HEART, SIX);
    add(NORTH, HEART, SEVEN);
    add(NORTH, DIAMOND, EIGHT);
    add(NORTH, DIAMOND, NINE);
    add(NORTH, DIAMOND, TEN);
    add(NORTH, CLUB, JACK);
    add(NORTH, CLUB, QUEEN);
    add(NORTH, CLUB, KING);
    hand_eval_t e = bid_eval_hand(&state, NORTH);
    EXPECT_TRUE(e.balanced);
}

TEST_F(HandEvalTest, UnbalancedHandWithVoid) {
    /* 5-4-4-0 distribution: void in diamonds → unbalanced */
    add(NORTH, SPADE, ACE);
    add(NORTH, SPADE, KING);
    add(NORTH, SPADE, QUEEN);
    add(NORTH, SPADE, JACK);
    add(NORTH, SPADE, TEN);
    add(NORTH, HEART, TWO);
    add(NORTH, HEART, THREE);
    add(NORTH, HEART, FOUR);
    add(NORTH, HEART, FIVE);
    add(NORTH, CLUB, SIX);
    add(NORTH, CLUB, SEVEN);
    add(NORTH, CLUB, EIGHT);
    add(NORTH, CLUB, NINE);
    hand_eval_t e = bid_eval_hand(&state, NORTH);
    EXPECT_FALSE(e.balanced);
}

TEST_F(HandEvalTest, LongestSuitPrefersSpadesOnTie) {
    /* 4 spades and 4 hearts: spade wins on tie (highest rank) */
    add(NORTH, SPADE, TWO);
    add(NORTH, SPADE, THREE);
    add(NORTH, SPADE, FOUR);
    add(NORTH, SPADE, FIVE);
    add(NORTH, HEART, SIX);
    add(NORTH, HEART, SEVEN);
    add(NORTH, HEART, EIGHT);
    add(NORTH, HEART, NINE);
    hand_eval_t e = bid_eval_hand(&state, NORTH);
    EXPECT_EQ(e.longest_suit, SPADE);
    EXPECT_EQ(e.longest_length, 4);
}

TEST_F(HandEvalTest, AceIsStopperOtherSuitsAreNot) {
    add(NORTH, CLUB, ACE);
    hand_eval_t e = bid_eval_hand(&state, NORTH);
    EXPECT_TRUE(e.has_stopper[CLUB]);
    EXPECT_FALSE(e.has_stopper[DIAMOND]);
    EXPECT_FALSE(e.has_stopper[HEART]);
    EXPECT_FALSE(e.has_stopper[SPADE]);
}

/* =========================================================================
 * 4. Auction Inference — bid_eval_infer
 * ========================================================================= */

class BidInferTest : public ::testing::Test {
   protected:
    game_t state;

    void SetUp() override {
        memset(&state, 0, sizeof(state));
        state.bid_count = 0;
    }

    void add_bid(direction_t bidder, bid_type_t type, int level,
                 color_t strain) {
        bid_t b;
        b.bidder = bidder;
        b.type = type;
        b.level = level;
        b.strain = strain;
        state.bids[state.bid_count++] = b;
    }
};

TEST_F(BidInferTest, InitialRangesAreFullyOpen) {
    bid_inference_t inf = bid_eval_infer(&state, NORTH);
    EXPECT_EQ(inf.min_hcp, 0);
    EXPECT_EQ(inf.max_hcp, 37);
    for (int s = CLUB; s <= SPADE; s++) {
        EXPECT_EQ(inf.min_length[s], 0);
        EXPECT_EQ(inf.max_length[s], 13);
    }
}

TEST_F(BidInferTest, OpeningPassCapsHCPAt12) {
    add_bid(NORTH, BID_PASS, 0, CLUB);
    bid_inference_t inf = bid_eval_infer(&state, NORTH);
    EXPECT_LE(inf.max_hcp, 12);
}

TEST_F(BidInferTest, OneNTImplies15To17BalancedHand) {
    add_bid(NORTH, BID_CALL, 1, NO_TRUMP);
    bid_inference_t inf = bid_eval_infer(&state, NORTH);
    EXPECT_EQ(inf.min_hcp, 15);
    EXPECT_EQ(inf.max_hcp, 17);
    EXPECT_TRUE(inf.likely_balanced);
}

TEST_F(BidInferTest, TwoNTImplies20To21HCP) {
    add_bid(NORTH, BID_CALL, 2, NO_TRUMP);
    bid_inference_t inf = bid_eval_infer(&state, NORTH);
    EXPECT_EQ(inf.min_hcp, 20);
    EXPECT_EQ(inf.max_hcp, 21);
    EXPECT_TRUE(inf.likely_balanced);
}

TEST_F(BidInferTest, OneLevelSuitBidImplies12HCPAnd4Cards) {
    add_bid(NORTH, BID_CALL, 1, HEART);
    bid_inference_t inf = bid_eval_infer(&state, NORTH);
    EXPECT_GE(inf.min_hcp, 12);
    EXPECT_GE(inf.min_length[HEART], 4);
}

TEST_F(BidInferTest, ThreeLevelPreemptIsWeakWith7Cards) {
    add_bid(NORTH, BID_CALL, 3, SPADE);
    bid_inference_t inf = bid_eval_infer(&state, NORTH);
    EXPECT_GE(inf.min_hcp, 6);
    EXPECT_LE(inf.max_hcp, 11);
    EXPECT_GE(inf.min_length[SPADE], 7);
}

TEST_F(BidInferTest, DoubleImpliesAtLeast12HCP) {
    add_bid(NORTH, BID_DOUBLE, 0, CLUB);
    bid_inference_t inf = bid_eval_infer(&state, NORTH);
    EXPECT_GE(inf.min_hcp, 12);
}

/* =========================================================================
 * 5. Heuristic String Parsing — heuristic_from_string
 * ========================================================================= */

TEST(HeuristicString, OpportunistString) {
    EXPECT_EQ(heuristic_from_string("opportunist"), AI_OPPORTUNIST);
}

TEST(HeuristicString, DefensiveString) {
    EXPECT_EQ(heuristic_from_string("defensive"), AI_DEFENSIVE);
}

TEST(HeuristicString, StrategistString) {
    EXPECT_EQ(heuristic_from_string("strategist"), AI_STRATEGIST);
}

TEST(HeuristicString, NullPointerReturnsAuto) {
    EXPECT_EQ(heuristic_from_string(NULL), AI_AUTO);
}

TEST(HeuristicString, EmptyStringReturnsAuto) {
    EXPECT_EQ(heuristic_from_string(""), AI_AUTO);
}

TEST(HeuristicString, UnknownStringReturnsAuto) {
    EXPECT_EQ(heuristic_from_string("random"), AI_AUTO);
}

/* =========================================================================
 * 6. Automatic Heuristic Selector — select_heuristic
 * ========================================================================= */

static ai_view_t make_view(direction_t declarer, vulnerability_t vul,
                           int ns_score, int ew_score) {
    ai_view_t v;
    memset(&v, 0, sizeof(v));
    v.declarer = declarer;
    v.vulnerability = vul;
    v.ns_score = ns_score;
    v.ew_score = ew_score;
    return v;
}

TEST(HeuristicSelect, NSVulnerableDeclarerChoosesDefensive) {
    ai_view_t v = make_view(NORTH, VULN_NS, 0, 0);
    EXPECT_EQ(select_heuristic(&v), AI_DEFENSIVE);
}

TEST(HeuristicSelect, EWVulnerableEastDeclarerChoosesDefensive) {
    ai_view_t v = make_view(EAST, VULN_EW, 0, 0);
    EXPECT_EQ(select_heuristic(&v), AI_DEFENSIVE);
}

TEST(HeuristicSelect, NonVulNotLastDealChoosesStrategist) {
    /* VULN_NONE: neither vulnerable, deal 1 → strategist */
    ai_view_t v = make_view(NORTH, VULN_NONE, 0, 0);
    EXPECT_EQ(select_heuristic(&v), AI_STRATEGIST);
}

TEST(HeuristicSelect, EWVulnerableButNSDeclarerIsNotVulChoosesStrategist) {
    /* EW are vulnerable, but NORTH (NS) declares → NORTH not vulnerable */
    ai_view_t v = make_view(NORTH, VULN_EW, 100, 50);
    EXPECT_EQ(select_heuristic(&v), AI_STRATEGIST);
}

/* =========================================================================
 * 7. Node Type Classification — expectiminimax_node_type
 * ========================================================================= */

TEST(NodeType, DeclarerIsMaxNode) {
    sim_node_t node = make_empty_node();
    node.current_player = NORTH;
    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NONE);
    EXPECT_EQ(expectiminimax_node_type(&node, &ctx), NODE_MAX);
}

TEST(NodeType, DummyIsAlsoMaxNode) {
    /* NORTH is declarer; SOUTH is dummy (partner of NORTH) */
    sim_node_t node = make_empty_node();
    node.current_player = SOUTH;
    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NONE);
    EXPECT_EQ(expectiminimax_node_type(&node, &ctx), NODE_MAX);
}

TEST(NodeType, EastDefenderIsMinNode) {
    sim_node_t node = make_empty_node();
    node.current_player = EAST;
    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NONE);
    EXPECT_EQ(expectiminimax_node_type(&node, &ctx), NODE_MIN);
}

TEST(NodeType, WestDefenderIsMinNode) {
    sim_node_t node = make_empty_node();
    node.current_player = WEST;
    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NONE);
    EXPECT_EQ(expectiminimax_node_type(&node, &ctx), NODE_MIN);
}

/* =========================================================================
 * 8. Legal Move Generation — sim_legal_moves_pub
 * ========================================================================= */

TEST(LegalMoves, MustFollowSuitWhenHoldingLedSuit) {
    sim_node_t node = make_empty_node();

    /* EAST led 3♠ */
    node.current_trick.leader = EAST;
    node.current_trick.cards[EAST] = card_create(SPADE, THREE);

    /* SOUTH has 5♠ and 5♥ — must follow spade */
    node.current_player = SOUTH;
    hand_add_card(&node.hands[SOUTH], card_create(SPADE, FIVE));
    hand_add_card(&node.hands[SOUTH], card_create(HEART, FIVE));

    search_context_t ctx = make_ctx(NO_TRUMP, 3, NORTH, VULN_NONE);
    card_t moves[13];
    int n = sim_legal_moves_pub(&node, &ctx, moves);

    ASSERT_EQ(n, 1);
    EXPECT_EQ(moves[0].color, SPADE);
}

TEST(LegalMoves, VoidInLedSuitAllCardsAreLegal) {
    sim_node_t node = make_empty_node();

    /* EAST led 3♠, but SOUTH has no spades */
    node.current_trick.leader = EAST;
    node.current_trick.cards[EAST] = card_create(SPADE, THREE);

    node.current_player = SOUTH;
    hand_add_card(&node.hands[SOUTH], card_create(HEART, FIVE));
    hand_add_card(&node.hands[SOUTH], card_create(HEART, SIX));

    search_context_t ctx = make_ctx(NO_TRUMP, 3, NORTH, VULN_NONE);
    card_t moves[13];
    int n = sim_legal_moves_pub(&node, &ctx, moves);

    /* Both heart cards are legal — void in spades */
    EXPECT_EQ(n, 2);
}

TEST(LegalMoves, LeadingTrickAllCardsLegal) {
    sim_node_t node = make_empty_node();

    /* Empty trick: NORTH leads with three cards in hand */
    node.current_player = NORTH;
    hand_add_card(&node.hands[NORTH], card_create(SPADE, ACE));
    hand_add_card(&node.hands[NORTH], card_create(HEART, KING));
    hand_add_card(&node.hands[NORTH], card_create(CLUB, TWO));

    search_context_t ctx = make_ctx(NO_TRUMP, 3, EAST, VULN_NONE);
    card_t moves[13];
    int n = sim_legal_moves_pub(&node, &ctx, moves);

    EXPECT_EQ(n, 3);
}

/* =========================================================================
 * 9. Card Application — sim_apply_card_pub
 * ========================================================================= */

TEST(ApplyCard, CardRemovedFromCurrentPlayerHand) {
    sim_node_t node = make_empty_node();
    hand_add_card(&node.hands[NORTH], card_create(SPADE, ACE));
    hand_add_card(&node.hands[NORTH], card_create(HEART, KING));
    node.current_player = NORTH;

    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NONE);
    card_t ace = card_create(SPADE, ACE);
    sim_node_t next = sim_apply_card_pub(&node, &ctx, ace);

    EXPECT_FALSE(hand_has_card(&next.hands[NORTH], ace));
    EXPECT_TRUE(hand_has_card(&next.hands[NORTH], card_create(HEART, KING)));
}

TEST(ApplyCard, CardAppearsInCurrentTrick) {
    sim_node_t node = make_empty_node();
    hand_add_card(&node.hands[NORTH], card_create(SPADE, ACE));
    node.current_player = NORTH;

    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NONE);
    card_t ace = card_create(SPADE, ACE);
    sim_node_t next = sim_apply_card_pub(&node, &ctx, ace);

    EXPECT_EQ(next.current_trick.cards[NORTH].id, ace.id);
}

TEST(ApplyCard, FourthCardResolvesTrickAndClearsIt) {
    /*
     * NORTH led K♥ (highest), EAST played 5♥, SOUTH played 3♥.
     * WEST plays 2♥ — the last card. NORTH wins (K♥ highest in NT).
     */
    sim_node_t node = make_empty_node();
    search_context_t ctx = make_ctx(NO_TRUMP, 3, SOUTH, VULN_NONE);

    node.current_trick.leader = NORTH;
    node.current_trick.cards[NORTH] = card_create(HEART, KING);
    node.current_trick.cards[EAST] = card_create(HEART, FIVE);
    node.current_trick.cards[SOUTH] = card_create(HEART, THREE);
    node.current_player = WEST;
    hand_add_card(&node.hands[WEST], card_create(HEART, TWO));

    sim_node_t next = sim_apply_card_pub(&node, &ctx, card_create(HEART, TWO));

    /* NORTH (NS) wins the trick */
    EXPECT_EQ(next.tricks_ns, 1);
    EXPECT_EQ(next.tricks_ew, 0);

    /* Trick cards are cleared after resolution */
    for (int p = 0; p < 4; p++) EXPECT_EQ(next.current_trick.cards[p].id, -1);

    /* Trick winner leads next */
    EXPECT_EQ(next.current_player, NORTH);
}

TEST(ApplyCard, TrumpBeatsHigherCardOfLedSuit) {
    /*
     * Contract: clubs are trump. NORTH led A♠, EAST K♠, SOUTH Q♠.
     * WEST (void in spades) plays 2♣ — trump overrules the Ace.
     */
    sim_node_t node = make_empty_node();
    search_context_t ctx = make_ctx(CLUB, 3, NORTH, VULN_NONE);

    node.current_trick.leader = NORTH;
    node.current_trick.cards[NORTH] = card_create(SPADE, ACE);
    node.current_trick.cards[EAST] = card_create(SPADE, KING);
    node.current_trick.cards[SOUTH] = card_create(SPADE, QUEEN);
    node.current_player = WEST;
    hand_add_card(&node.hands[WEST], card_create(CLUB, TWO));

    sim_node_t next = sim_apply_card_pub(&node, &ctx, card_create(CLUB, TWO));

    /* WEST (EW) wins with 2♣ trump */
    EXPECT_EQ(next.tricks_ew, 1);
    EXPECT_EQ(next.tricks_ns, 0);
}

/* =========================================================================
 * 10. Opportunist Heuristic — heuristic_opportunist
 * ========================================================================= */

TEST(OpportunistHeuristic, ExactlyMadeContractScores7Times150) {
    /* Contract 1♠, NS won 7 tricks exactly. No cards remain (sure=0). */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 7;
    search_context_t ctx = make_ctx(SPADE, 1, NORTH, VULN_NONE);
    /* score = 7*150 = 1050, shortfall=0, no game/slam/over bonus */
    EXPECT_EQ(heuristic_opportunist(&node, &ctx), 1050);
}

TEST(OpportunistHeuristic, OneUnderPenalty20PerTrick) {
    /* NS won 6 tricks, need 7 for 1♠ — shortfall 1 */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 6;
    search_context_t ctx = make_ctx(SPADE, 1, NORTH, VULN_NONE);
    /* score = 6*150 - 1*20 = 900 - 20 = 880 */
    EXPECT_EQ(heuristic_opportunist(&node, &ctx), 880);
}

TEST(OpportunistHeuristic, GameBonusAddedNonVulnerable) {
    /* Contract 4♠ (game), NS won 10 tricks */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 10;
    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NONE);
    /* score = 10*150 + 300(game bonus) = 1800 */
    EXPECT_EQ(heuristic_opportunist(&node, &ctx), 1800);
}

TEST(OpportunistHeuristic, VulnerableGameBonusIsHigher) {
    /* Same as above but NS vulnerable */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 10;
    search_context_t ctx = make_ctx(SPADE, 4, NORTH, VULN_NS);
    /* score = 10*150 + 500(vul game bonus) = 2000 */
    EXPECT_EQ(heuristic_opportunist(&node, &ctx), 2000);
}

TEST(OpportunistHeuristic, GrandSlamBonusApplied) {
    /* Contract 7♠, NS won all 13 tricks */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 13;
    search_context_t ctx = make_ctx(SPADE, 7, NORTH, VULN_NONE);
    /* score = 13*150 + 1000(grand slam) + 300(game bonus) = 3250 */
    EXPECT_EQ(heuristic_opportunist(&node, &ctx), 3250);
}

TEST(OpportunistHeuristic, MoreTricksAlwaysScoresHigher) {
    search_context_t ctx = make_ctx(SPADE, 2, NORTH, VULN_NONE);

    sim_node_t good = make_empty_node();
    good.tricks_ns = 8;

    sim_node_t bad = make_empty_node();
    bad.tricks_ns = 6;

    EXPECT_GT(heuristic_opportunist(&good, &ctx),
              heuristic_opportunist(&bad, &ctx));
}

/* =========================================================================
 * 11. Defensive Heuristic — heuristic_defensive
 * ========================================================================= */

TEST(DefensiveHeuristic, MadeContractGetsSafetyBonus) {
    /* Contract 1♠ (need 7), NS won 8 tricks */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 8;
    search_context_t ctx = make_ctx(SPADE, 1, NORTH, VULN_NONE);
    /* guaranteed=8 >= needed=7:
     *   score += 8*100 + 300(safety) → 1100
     *   score += decl_tricks(8)*100 → +800
     *   total = 1900 */
    EXPECT_EQ(heuristic_defensive(&node, &ctx), 1900);
}

TEST(DefensiveHeuristic, ShortfallPenaltyNonVulnerableIs75PerTrick) {
    /* NS won 5 tricks, need 7 → shortfall 2 */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 5;
    search_context_t ctx = make_ctx(SPADE, 1, NORTH, VULN_NONE);
    /* score -= 2*75 = -150, score += 5*100 = 500, total = 350 */
    EXPECT_EQ(heuristic_defensive(&node, &ctx), 350);
}

TEST(DefensiveHeuristic, VulnerablePenaltyIsHigherThanNonVulnerable) {
    sim_node_t node = make_empty_node();
    node.tricks_ns = 5; /* shortfall 2 in both cases */

    search_context_t ctx_vul = make_ctx(SPADE, 1, NORTH, VULN_NS);
    search_context_t ctx_nonvul = make_ctx(SPADE, 1, NORTH, VULN_NONE);

    EXPECT_LT(heuristic_defensive(&node, &ctx_vul),
              heuristic_defensive(&node, &ctx_nonvul));
}

TEST(DefensiveHeuristic, FinesseDependencyReducesScore) {
    /*
     * Declarer (NORTH) with Q♠ but no K♠ is a finesse dependency.
     * Compare against holding K♠+Q♠ (no finesse needed).
     */
    search_context_t ctx = make_ctx(NO_TRUMP, 3, NORTH, VULN_NONE);

    sim_node_t node_finesse = make_empty_node();
    node_finesse.tricks_ns = 9; /* made 3NT */
    hand_add_card(&node_finesse.hands[NORTH], card_create(SPADE, QUEEN));
    /* No king → finesse dependency */

    sim_node_t node_clean = make_empty_node();
    node_clean.tricks_ns = 9;
    hand_add_card(&node_clean.hands[NORTH], card_create(SPADE, KING));
    hand_add_card(&node_clean.hands[NORTH], card_create(SPADE, QUEEN));
    /* King present → no finesse dependency */

    EXPECT_LT(heuristic_defensive(&node_finesse, &ctx),
              heuristic_defensive(&node_clean, &ctx));
}

/* =========================================================================
 * 12. Strategist Heuristic — heuristic_strategist
 * ========================================================================= */

TEST(StrategistHeuristic,
     HoldingAllMastersScoresBetterThanOpponentsHoldingAll) {
    search_context_t ctx = make_ctx(NO_TRUMP, 3, NORTH, VULN_NONE);

    /* node_master: NORTH (declarer) holds the Ace in every suit */
    sim_node_t node_master = make_empty_node();
    hand_add_card(&node_master.hands[NORTH], card_create(SPADE, ACE));
    hand_add_card(&node_master.hands[NORTH], card_create(HEART, ACE));
    hand_add_card(&node_master.hands[NORTH], card_create(DIAMOND, ACE));
    hand_add_card(&node_master.hands[NORTH], card_create(CLUB, ACE));

    /* node_opponent: EAST (defender) holds the Ace in spades only */
    sim_node_t node_opponent = make_empty_node();
    hand_add_card(&node_opponent.hands[EAST], card_create(SPADE, ACE));

    EXPECT_GT(heuristic_strategist(&node_master, &ctx),
              heuristic_strategist(&node_opponent, &ctx));
}

TEST(StrategistHeuristic, MoreDeclarerTricksScoresHigher) {
    search_context_t ctx = make_ctx(NO_TRUMP, 3, NORTH, VULN_NONE);

    sim_node_t node_more = make_empty_node();
    node_more.tricks_ns = 9;

    sim_node_t node_fewer = make_empty_node();
    node_fewer.tricks_ns = 5;

    EXPECT_GT(heuristic_strategist(&node_more, &ctx),
              heuristic_strategist(&node_fewer, &ctx));
}

/* =========================================================================
 * 13. ExpectiMinimax Core — expectiminimax
 * ========================================================================= */

TEST(ExpectiMinimax, TerminalNodeReturnsExactHeuristicValue) {
    /* All hands empty and trick cleared — the deal is over */
    sim_node_t node = make_empty_node();
    node.tricks_ns = 7;
    node.tricks_ew = 6;

    search_context_t ctx = make_ctx(SPADE, 1, NORTH, VULN_NONE);
    search_config_t cfg = make_cfg(AI_OPPORTUNIST, 5);

    float result = expectiminimax(&node, &ctx, 5, -FLT_MAX, FLT_MAX, &cfg);
    float expected = (float)heuristic_opportunist(&node, &ctx);
    EXPECT_FLOAT_EQ(result, expected);
}

TEST(ExpectiMinimax, DepthZeroReturnsHeuristicWithoutSearch) {
    sim_node_t node = make_empty_node();
    /* One card still in hand — not terminal, but depth=0 forces heuristic */
    hand_add_card(&node.hands[NORTH], card_create(SPADE, ACE));
    node.tricks_ns = 4;

    search_context_t ctx = make_ctx(SPADE, 1, NORTH, VULN_NONE);
    search_config_t cfg = make_cfg(AI_OPPORTUNIST, 0);

    float result = expectiminimax(&node, &ctx, 0, -FLT_MAX, FLT_MAX, &cfg);
    float expected = (float)heuristic_opportunist(&node, &ctx);
    EXPECT_FLOAT_EQ(result, expected);
}

TEST(ExpectiMinimax, MaxNodePrefersCardThatWinsTheTrick) {
    /*
     * NORTH is declarer (MAX) with one card to choose.
     * Position A: NORTH has A♠, opponents have K♠/Q♠/J♠ → NORTH wins.
     * Position B: NORTH has 2♠, opponents have A♠/K♠/Q♠ → NORTH loses.
     * Playing the Ace must score strictly better than playing the Deuce.
     */
    search_context_t ctx = make_ctx(SPADE, 1, NORTH, VULN_NONE);
    search_config_t cfg = make_cfg(AI_OPPORTUNIST, 3);

    sim_node_t node_ace = make_empty_node();
    hand_add_card(&node_ace.hands[NORTH], card_create(SPADE, ACE));
    hand_add_card(&node_ace.hands[EAST], card_create(SPADE, KING));
    hand_add_card(&node_ace.hands[SOUTH], card_create(SPADE, QUEEN));
    hand_add_card(&node_ace.hands[WEST], card_create(SPADE, JACK));
    node_ace.current_player = NORTH;
    node_ace.tricks_ns = 6;
    node_ace.tricks_ew = 6;

    float score_ace = expectiminimax_from_card(
        &node_ace, &ctx, card_create(SPADE, ACE), 3, &cfg);

    sim_node_t node_deuce = make_empty_node();
    hand_add_card(&node_deuce.hands[NORTH], card_create(SPADE, TWO));
    hand_add_card(&node_deuce.hands[EAST], card_create(SPADE, ACE));
    hand_add_card(&node_deuce.hands[SOUTH], card_create(SPADE, KING));
    hand_add_card(&node_deuce.hands[WEST], card_create(SPADE, QUEEN));
    node_deuce.current_player = NORTH;
    node_deuce.tricks_ns = 6;
    node_deuce.tricks_ew = 6;

    float score_deuce = expectiminimax_from_card(
        &node_deuce, &ctx, card_create(SPADE, TWO), 3, &cfg);

    EXPECT_GT(score_ace, score_deuce);
}

TEST(ExpectiMinimax, MinNodePrefersCardThatDeniesDeclarerTrick) {
    /*
     * EAST is a defender (MIN node) playing the 4th and last card of the trick.
     * Trick order: SOUTH leads → WEST → NORTH → EAST (4th).
     *
     * get_next_player: SOUTH(2)→WEST(3)→NORTH(0)→EAST(1)→SOUTH(2)...
     * So SOUTH led, WEST and NORTH already played, EAST plays last.
     *
     * Scenario A: EAST has A♥ → beats N's K♥ → EW wins trick.
     * Scenario B: EAST has 4♥ → loses to N's K♥ → NS wins trick.
     *
     * Since EAST plays the 4th card, the trick resolves immediately after
     * EAST's play and the game is terminal (all hands empty).
     * EW winning is worse for declarer (NS) → lower defensive heuristic score.
     */
    search_context_t ctx = make_ctx(NO_TRUMP, 3, NORTH, VULN_NONE);

    /* Shared base: S led 3♥ (low), W played 5♥ (low), N played K♥ (high) */
    sim_node_t base = make_empty_node();
    base.current_trick.leader = SOUTH;
    base.current_trick.cards[SOUTH] = card_create(HEART, THREE);
    base.current_trick.cards[WEST] = card_create(HEART, FIVE);
    base.current_trick.cards[NORTH] = card_create(HEART, KING);
    /* cards[EAST].id == -1: EAST plays last */
    base.current_player = EAST;
    base.tricks_ns = 6;
    base.tricks_ew = 5;

    /* Scenario A: EAST plays A♥ → EW wins trick → tricks_ew = 6 */
    sim_node_t node_A = base;
    hand_add_card(&node_A.hands[EAST], card_create(HEART, ACE));

    search_config_t cfg_A = make_cfg(AI_DEFENSIVE, 3);
    float score_A = expectiminimax_from_card(
        &node_A, &ctx, card_create(HEART, ACE), 3, &cfg_A);
    /* tricks_ns=6, shortfall=3 → defensive score = 375 */

    /* Scenario B: EAST plays 4♥ → NS wins (K♥ highest) → tricks_ns = 7 */
    sim_node_t node_B = base;
    hand_add_card(&node_B.hands[EAST], card_create(HEART, FOUR));

    search_config_t cfg_B = make_cfg(AI_DEFENSIVE, 3);
    float score_B = expectiminimax_from_card(
        &node_B, &ctx, card_create(HEART, FOUR), 3, &cfg_B);
    /* tricks_ns=7, shortfall=2 → defensive score = 550 */

    /* EW winning the trick (A♥) produces a lower score for declarer */
    EXPECT_LT(score_A, score_B);
}

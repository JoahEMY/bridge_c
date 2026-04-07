/**
 * @file test_game.cpp
 * @brief GoogleTest suite for game.c (F11 Game Engine)
 */

#include <gtest/gtest.h>

extern "C" {
#include <stdlib.h>
#include <time.h>

#include "core/card.h"
#include "core/game.h"
#include "core/player.h"
#include "core/type.h"
}

// ============================================================================
// Test Fixture
// ============================================================================

class GameTest : public ::testing::Test {
   protected:
    game_t game;

    void SetUp() override {
        memset(&game, 0, sizeof(game_t));
        srand(time(NULL));
        /* Initialize history/future to NULL for safe TearDown */
        game.history = NULL;
        game.future = NULL;
    }

    void TearDown() override {
        /* Free the undo (history) chain */
        game_t *h = game.history;
        while (h) {
            game_t *prev = h->history;
            h->history = NULL;
            h->future = NULL;
            free(h);
            h = prev;
        }

        /* Free the redo (future) chain */
        game_t *f = game.future;
        while (f) {
            game_t *next = f->future;
            f->history = NULL;
            f->future = NULL;
            free(f);
            f = next;
        }
    }
};

// ============================================================================
// game_init Tests
// ============================================================================

TEST_F(GameTest, InitSetsCurrentPlayerToNorth) {
    game_init(&game);
    EXPECT_EQ(game.current_player, NORTH);
}

TEST_F(GameTest, InitCreatesEmptyHands) {
    game_init(&game);
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(hand_count(&game.player_list[i].hand), 0);
    }
}

TEST_F(GameTest, InitSetsCorrectPlacements) {
    game_init(&game);
    EXPECT_EQ(game.player_list[NORTH].placement, NORTH);
    EXPECT_EQ(game.player_list[EAST].placement, EAST);
    EXPECT_EQ(game.player_list[SOUTH].placement, SOUTH);
    EXPECT_EQ(game.player_list[WEST].placement, WEST);
}

TEST_F(GameTest, InitMarksAllTrickCardsInvalid) {
    game_init(&game);
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(game.current_trick.cards[i].id, -1);
    }
}

TEST_F(GameTest, InitSetsBidCountToZero) {
    game_init(&game);
    EXPECT_EQ(game.bid_count, 0);
}

// ============================================================================
// game_new / game_free Tests
// ============================================================================

TEST_F(GameTest, NewAllocatesGameOnHeap) {
    game_t *heap_game = game_new();
    ASSERT_NE(heap_game, nullptr);
    game_free(heap_game);
}

TEST_F(GameTest, NewInitializesGameState) {
    game_t *heap_game = game_new();
    ASSERT_NE(heap_game, nullptr);

    EXPECT_EQ(heap_game->current_player, NORTH);
    EXPECT_EQ(heap_game->bid_count, 0);

    game_free(heap_game);
}

TEST_F(GameTest, FreeHandlesNullPointer) {
    game_free(nullptr);  // Should not crash
    SUCCEED();           // Test passes if no crash
}

// ============================================================================
// game_deal Tests
// ============================================================================

TEST_F(GameTest, DealGivesEachPlayer13Cards) {
    game_init(&game);
    game_deal(&game);

    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(hand_count(&game.player_list[i].hand), 13);
    }
}

TEST_F(GameTest, DealDistributes52CardsTotal) {
    game_init(&game);
    game_deal(&game);

    int total = 0;
    for (int i = 0; i < 4; i++) {
        total += hand_count(&game.player_list[i].hand);
    }
    EXPECT_EQ(total, 52);
}

// ============================================================================
// game_is_legal_move Tests
// ============================================================================

TEST_F(GameTest, IsLegalMoveReturnsFalseForWrongPlayer) {
    game_init(&game);
    game_deal(&game);
    game.phase = PHASE_PLAY;

    // NORTH's turn, try to play as EAST
    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[EAST], card);

    EXPECT_FALSE(game_is_legal_move(&game, EAST, card));
}

TEST_F(GameTest, IsLegalMoveReturnsFalseForCardNotHeld) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.current_player = NORTH;

    card_t card = card_create(CLUB, ACE);
    // Don't add card to hand

    EXPECT_FALSE(game_is_legal_move(&game, NORTH, card));
}

TEST_F(GameTest, IsLegalMoveReturnsTrueForFirstCardOfTrick) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.current_player = NORTH;

    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);

    EXPECT_TRUE(game_is_legal_move(&game, NORTH, card));
}

TEST_F(GameTest, IsLegalMoveEnforcesFollowSuit) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.current_player = NORTH;

    // NORTH plays HEART lead
    card_t lead_card = card_create(HEART, KING);
    player_add_card(&game.player_list[NORTH], lead_card);
    game_play_card(&game, NORTH, lead_card);

    // EAST has HEART but tries to play SPADE
    card_t heart = card_create(HEART, TEN);
    card_t spade = card_create(SPADE, ACE);
    player_add_card(&game.player_list[EAST], heart);
    player_add_card(&game.player_list[EAST], spade);

    EXPECT_FALSE(game_is_legal_move(&game, EAST, spade));
    EXPECT_TRUE(game_is_legal_move(&game, EAST, heart));
}

TEST_F(GameTest, IsLegalMoveAllowsDifferentSuitWhenVoid) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.current_player = NORTH;

    // NORTH plays HEART lead
    card_t lead_card = card_create(HEART, KING);
    player_add_card(&game.player_list[NORTH], lead_card);
    game_play_card(&game, NORTH, lead_card);

    // EAST has NO HEART, only SPADE
    card_t spade = card_create(SPADE, ACE);
    player_add_card(&game.player_list[EAST], spade);

    EXPECT_TRUE(game_is_legal_move(&game, EAST, spade));
}

TEST_F(GameTest, IsLegalMoveReturnsFalseWhenNotInPlayPhase) {
    game_init(&game);
    game.current_player = NORTH;
    // phase is PHASE_BIDDING by default

    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);

    EXPECT_FALSE(game_is_legal_move(&game, NORTH, card));

    // Also test PHASE_FINISHED
    game.phase = PHASE_FINISHED;
    EXPECT_FALSE(game_is_legal_move(&game, NORTH, card));
}

// ============================================================================
// game_play_card Tests
// ============================================================================

TEST_F(GameTest, PlayCardRemovesCardFromHand) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.current_player = NORTH;

    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);

    EXPECT_EQ(hand_count(&game.player_list[NORTH].hand), 1);
    game_play_card(&game, NORTH, card);
    EXPECT_EQ(hand_count(&game.player_list[NORTH].hand), 0);
}

TEST_F(GameTest, PlayCardAddsCardToTrick) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.current_player = NORTH;

    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);
    game_play_card(&game, NORTH, card);

    EXPECT_TRUE(card_is_equal(game.current_trick.cards[NORTH], card));
}

TEST_F(GameTest, PlayCardAdvancesToNextPlayer) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.current_player = NORTH;

    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);
    game_play_card(&game, NORTH, card);

    EXPECT_EQ(game.current_player, EAST);
}

TEST_F(GameTest, PlayCardCompletesTrick) {
    /* NORTH leads CLUB ACE (highest), so NORTH wins the trick.
     * After completing: trick cards cleared, played_trick_count incremented,
     * NORTH's tricks_won incremented, current_player back to NORTH. */
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.trump = NO_TRUMP;

    card_t cards[4] = {card_create(CLUB, ACE), card_create(CLUB, KING),
                       card_create(CLUB, QUEEN), card_create(CLUB, JACK)};

    for (int i = 0; i < 4; i++) {
        player_add_card(&game.player_list[i], cards[i]);
        game_play_card(&game, (direction_t)i, cards[i]);
    }

    /* Trick cards must be cleared */
    for (int i = 0; i < 4; i++) EXPECT_EQ(game.current_trick.cards[i].id, -1);

    /* played_trick_count must have been incremented */
    EXPECT_EQ(game.played_trick_count, 1);

    /* NORTH won → tricks_won incremented, EAST/SOUTH/WEST unchanged */
    EXPECT_EQ(game.player_list[NORTH].tricks_won, 1);
    EXPECT_EQ(game.player_list[EAST].tricks_won, 0);
    EXPECT_EQ(game.player_list[SOUTH].tricks_won, 0);
    EXPECT_EQ(game.player_list[WEST].tricks_won, 0);

    /* Winner leads the next trick */
    EXPECT_EQ(game.current_player, NORTH);
}

TEST_F(GameTest, PlayCardWinnerLeadsNextTrick) {
    game_init(&game);
    game.phase = PHASE_PLAY;
    game.trump = NO_TRUMP;

    // NORTH plays ACE (highest)
    card_t ace = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], ace);
    game_play_card(&game, NORTH, ace);

    // Others play lower cards
    for (int i = 1; i < 4; i++) {
        card_t card = card_create(CLUB, (value_t)(ACE - i));
        player_add_card(&game.player_list[i], card);
        game_play_card(&game, (direction_t)i, card);
    }

    // NORTH should be current player (won trick)
    EXPECT_EQ(game.current_player, NORTH);
}

// ============================================================================
// game_trick_winner Tests
// ============================================================================

TEST_F(GameTest, TrickWinnerReturnsHighestCard) {
    game_init(&game);
    game.trump = NO_TRUMP;

    /* Must set leader so game_trick_winner starts from the right player. */
    game.current_trick.leader = NORTH;
    game.current_trick.cards[NORTH] = card_create(CLUB, KING);
    game.current_trick.cards[EAST] = card_create(CLUB, ACE);
    game.current_trick.cards[SOUTH] = card_create(CLUB, QUEEN);
    game.current_trick.cards[WEST] = card_create(CLUB, JACK);

    EXPECT_EQ(game_trick_winner(&game), EAST);
}

TEST_F(GameTest, TrickWinnerLeaderWinsWithDifferentSuitNoTrump) {
    /* Leader plays SPADE, others play off-suit. Leader must win. */
    game_init(&game);
    game.trump = NO_TRUMP;

    game.current_trick.leader = EAST;
    game.current_trick.cards[EAST] = card_create(SPADE, THREE);
    game.current_trick.cards[SOUTH] =
        card_create(HEART, ACE); /* higher value but wrong suit */
    game.current_trick.cards[WEST] = card_create(DIAMOND, ACE);
    game.current_trick.cards[NORTH] = card_create(CLUB, ACE);

    EXPECT_EQ(game_trick_winner(&game), EAST);
}

TEST_F(GameTest, TrickWinnerReturnsTrumpOverNonTrump) {
    game_init(&game);
    game.trump = HEART;

    game.current_trick.leader = NORTH;
    game.current_trick.cards[NORTH] = card_create(CLUB, ACE);
    game.current_trick.cards[EAST] = card_create(HEART, TWO); /* lowest trump */
    game.current_trick.cards[SOUTH] = card_create(CLUB, KING);
    game.current_trick.cards[WEST] = card_create(CLUB, QUEEN);

    EXPECT_EQ(game_trick_winner(&game), EAST);
}

TEST_F(GameTest, TrickWinnerHighestTrumpWins) {
    /* Multiple trumps played — highest trump must win. */
    game_init(&game);
    game.trump = HEART;

    game.current_trick.leader = NORTH;
    game.current_trick.cards[NORTH] = card_create(HEART, FIVE);
    game.current_trick.cards[EAST] = card_create(HEART, KING);
    game.current_trick.cards[SOUTH] =
        card_create(HEART, ACE); /* highest trump */
    game.current_trick.cards[WEST] = card_create(HEART, TWO);

    EXPECT_EQ(game_trick_winner(&game), SOUTH);
}

TEST_F(GameTest, TrickWinnerLeaderNotNorth) {
    /* Verify leader is respected when it is not NORTH. */
    game_init(&game);
    game.trump = NO_TRUMP;

    game.current_trick.leader = WEST;
    game.current_trick.cards[WEST] = card_create(DIAMOND, KING);
    game.current_trick.cards[NORTH] = card_create(DIAMOND, ACE); /* highest */
    game.current_trick.cards[EAST] = card_create(DIAMOND, QUEEN);
    game.current_trick.cards[SOUTH] = card_create(DIAMOND, JACK);

    EXPECT_EQ(game_trick_winner(&game), NORTH);
}

// ============================================================================
// game_is_finished Tests
// ============================================================================

TEST_F(GameTest, IsFinishedReturnsFalseAfterDeal) {
    game_init(&game);
    game_deal(&game);

    EXPECT_FALSE(game_is_finished(&game));
}

TEST_F(GameTest, IsFinishedReturnsTrueWhenPhaseFinished) {
    game_init(&game);
    game.phase = PHASE_FINISHED;

    EXPECT_TRUE(game_is_finished(&game));
}

TEST_F(GameTest, FullGameTransitionsToPhaseFinished) {
    /* Play all 52 cards across 13 tricks and verify PHASE_FINISHED is set. */
    game_init(&game);
    game.trump = NO_TRUMP;
    game.phase = PHASE_PLAY;

    /* Give each player 13 cards of their own suit+direction to keep it simple.
     * NORTH/SOUTH get CLUB/SPADE, EAST/WEST get HEART/DIAMOND — all same suit
     * so follow-suit is always satisfied. We give all 4 the same suit value
     * just to fill 13 cards each. */
    card_t hands[4][13];
    for (int p = 0; p < 4; p++) {
        color_t suit = (color_t)p; /* CLUB=N, DIAMOND=E, HEART=S, SPADE=W */
        for (int v = 0; v < 13; v++) {
            hands[p][v] = card_create(suit, (value_t)(TWO + v));
            player_add_card(&game.player_list[p], hands[p][v]);
        }
    }

    /* Play all 13 tricks. Each trick: every player plays from their suit.
     * The leader always leads their suit, others can't follow → they play
     * freely. current_player starts at NORTH. */
    for (int trick = 0; trick < 13; trick++) {
        direction_t leader = game.current_player;
        for (int i = 0; i < 4; i++) {
            direction_t p = (direction_t)((leader + i) % 4);
            game_play_card(&game, p, hands[p][trick]);
        }
    }

    EXPECT_EQ(game.phase, PHASE_FINISHED);
    EXPECT_EQ(game.played_trick_count, 13);

    /* All hands must be empty */
    for (int p = 0; p < 4; p++)
        EXPECT_EQ(hand_count(&game.player_list[p].hand), 0);
}

// ============================================================================
// game_calculate_score Tests
// ============================================================================

TEST_F(GameTest, ScorePassedOutIsZero) {
    game_init(&game);
    /* contract_level = 0 (passed out): score must be 0 */
    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.declarer_total, 0);
}

TEST_F(GameTest, ScoreOneSpadeMakingExact) {
    /* 1S by North, not vulnerable, undoubled, making 7 tricks.
     * Below the line: 1 × 30 = 30 (minor → major)
     * Partscore bonus: 50
     * Total: 80 */
    game_init(&game);
    game.contract_level = 1;
    game.trump = SPADE;
    game.declarer = NORTH;
    game.vulnerability = VULN_NONE;
    game.player_list[NORTH].tricks_won = 5;
    game.player_list[SOUTH].tricks_won = 2; /* 5+2=7 = 6+1 */

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 7);
    EXPECT_EQ(r.overtricks, 0);
    EXPECT_EQ(r.below_the_line, 30);
    EXPECT_EQ(r.partscore_bonus, 50);
    EXPECT_EQ(r.game_bonus, 0);
    EXPECT_EQ(r.declarer_total, 80); /* 30 + 50 */
}

TEST_F(GameTest, ScoreFourSpadesWithOvertricks) {
    /* 4S by North, vulnerable, undoubled, making 12 tricks (2 overtricks).
     * Below the line: 4 × 30 = 120 (≥100 → game bonus)
     * Overtrick: 2 × 30 = 60
     * Game bonus: 500 (vulnerable)
     * Total: 120 + 60 + 500 = 680 */
    game_init(&game);
    game.contract_level = 4;
    game.trump = SPADE;
    game.declarer = NORTH;
    game.vulnerability = VULN_NS;
    game.player_list[NORTH].tricks_won = 8;
    game.player_list[SOUTH].tricks_won = 4; /* 12 = 6+4+2 overtricks */

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 12);
    EXPECT_EQ(r.overtricks, 2);
    EXPECT_EQ(r.below_the_line, 120);
    EXPECT_EQ(r.overtrick_bonus, 60);
    EXPECT_EQ(r.game_bonus, 500);
    EXPECT_EQ(r.declarer_total, 680);
}

TEST_F(GameTest, ScoreUndertrickPenaltyNotVul) {
    /* 3NT by North, not vulnerable, undoubled, making only 7 tricks (2 down).
     * Undertrick penalty: 2 × 50 = 100
     * Total: -100 */
    game_init(&game);
    game.contract_level = 3;
    game.trump = NO_TRUMP;
    game.declarer = NORTH;
    game.vulnerability = VULN_NONE;
    game.player_list[NORTH].tricks_won = 5;
    game.player_list[SOUTH].tricks_won = 2; /* 7 = 9 needed, 2 down */

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 7);
    EXPECT_EQ(r.overtricks, -2);
    EXPECT_EQ(r.undertrick_pen, 100);
    EXPECT_EQ(r.declarer_total, -100);
}

TEST_F(GameTest, ScoreThreeNTMakingExact) {
    /* 3NT by East, not vulnerable, undoubled, making 9 tricks.
     * Below the line: 40 + 30 + 30 = 100 (≥100 → game)
     * Game bonus: 300 (not-vul)
     * Total: 100 + 300 = 400 */
    game_init(&game);
    game.contract_level = 3;
    game.trump = NO_TRUMP;
    game.declarer = EAST;
    game.vulnerability = VULN_NONE;
    game.player_list[EAST].tricks_won = 6;
    game.player_list[WEST].tricks_won = 3;

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.below_the_line, 100);
    EXPECT_EQ(r.game_bonus, 300);
    EXPECT_EQ(r.declarer_total, 400);
}

TEST_F(GameTest, ScoreSmallSlamNotVul) {
    /* 6S by North, not vulnerable, undoubled, making exactly 12 tricks.
     * Below the line: 6 × 30 = 180
     * Game bonus: 300 (not-vul, ≥100)
     * Slam bonus: 500 (small slam not-vul)
     * Total: 180 + 300 + 500 = 980 */
    game_init(&game);
    game.contract_level = 6;
    game.trump = SPADE;
    game.declarer = NORTH;
    game.vulnerability = VULN_NONE;
    game.player_list[NORTH].tricks_won = 8;
    game.player_list[SOUTH].tricks_won = 4;

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 12);
    EXPECT_EQ(r.overtricks, 0);
    EXPECT_EQ(r.below_the_line, 180);
    EXPECT_EQ(r.slam_bonus, 500);
    EXPECT_EQ(r.game_bonus, 300);
    EXPECT_EQ(r.declarer_total, 980);
}

TEST_F(GameTest, ScoreGrandSlamVul) {
    /* 7H by South, vulnerable, undoubled, making exactly 13 tricks.
     * Below the line: 7 × 30 = 210
     * Game bonus: 500 (vul, ≥100)
     * Slam bonus: 1500 (grand slam vul)
     * Total: 210 + 500 + 1500 = 2210 */
    game_init(&game);
    game.contract_level = 7;
    game.trump = HEART;
    game.declarer = SOUTH;
    game.vulnerability = VULN_NS;
    game.player_list[SOUTH].tricks_won = 7;
    game.player_list[NORTH].tricks_won = 6;

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 13);
    EXPECT_EQ(r.overtricks, 0);
    EXPECT_EQ(r.below_the_line, 210);
    EXPECT_EQ(r.slam_bonus, 1500);
    EXPECT_EQ(r.game_bonus, 500);
    EXPECT_EQ(r.declarer_total, 2210);
}

TEST_F(GameTest, ScoreDoubledMakingWithOvertrick) {
    /* 2H doubled by North, not vulnerable, making 10 tricks (2 overtricks).
     * Below the line: 2 × 30 × 2 = 120
     * Overtrick: 2 × 100 = 200 (doubled not-vul)
     * Insult bonus: 50
     * Game bonus: 300 (not-vul, ≥100)
     * Total: 120 + 200 + 50 + 300 = 670 */
    game_init(&game);
    game.contract_level = 2;
    game.trump = HEART;
    game.declarer = NORTH;
    game.vulnerability = VULN_NONE;
    game.player_list[NORTH].tricks_won = 6;
    game.player_list[SOUTH].tricks_won = 4;
    /* Add a double bid to the auction */
    game.bids[0] = (bid_t){NORTH, BID_CALL, 2, HEART};
    game.bids[1] = (bid_t){EAST, BID_DOUBLE, 0, NO_TRUMP};
    game.bids[2] = (bid_t){SOUTH, BID_PASS, 0, NO_TRUMP};
    game.bids[3] = (bid_t){WEST, BID_PASS, 0, NO_TRUMP};
    game.bids[4] = (bid_t){NORTH, BID_PASS, 0, NO_TRUMP};
    game.bid_count = 5;

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 10);
    EXPECT_EQ(r.overtricks, 2);
    EXPECT_EQ(r.below_the_line, 120);
    EXPECT_EQ(r.overtrick_bonus, 200);
    EXPECT_EQ(r.insult_bonus, 50);
    EXPECT_EQ(r.game_bonus, 300);
    EXPECT_EQ(r.declarer_total, 670);
}

TEST_F(GameTest, ScoreDoubledUndertricksNotVul) {
    /* 4S doubled by North, not vulnerable, making only 7 tricks (3 down).
     * Doubled undertrick penalty not-vul: 100 + 200 + 200 = 500
     * Total: -500 */
    game_init(&game);
    game.contract_level = 4;
    game.trump = SPADE;
    game.declarer = NORTH;
    game.vulnerability = VULN_NONE;
    game.player_list[NORTH].tricks_won = 4;
    game.player_list[SOUTH].tricks_won = 3;
    /* Add double to auction */
    game.bids[0] = (bid_t){NORTH, BID_CALL, 4, SPADE};
    game.bids[1] = (bid_t){EAST, BID_DOUBLE, 0, NO_TRUMP};
    game.bids[2] = (bid_t){SOUTH, BID_PASS, 0, NO_TRUMP};
    game.bids[3] = (bid_t){WEST, BID_PASS, 0, NO_TRUMP};
    game.bids[4] = (bid_t){NORTH, BID_PASS, 0, NO_TRUMP};
    game.bid_count = 5;

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 7);
    EXPECT_EQ(r.overtricks, -3);
    EXPECT_EQ(r.undertrick_pen, 500);
    EXPECT_EQ(r.declarer_total, -500);
}

TEST_F(GameTest, ScoreRedoubledMaking) {
    /* 3NT redoubled by East, vulnerable, making 10 tricks (1 overtrick).
     * Below the line: (40 + 30 + 30) × 4 = 400
     * Overtrick: 1 × 400 = 400 (redoubled vul)
     * Insult bonus: 50
     * Game bonus: 500 (vul)
     * Total: 400 + 400 + 50 + 500 = 1350 */
    game_init(&game);
    game.contract_level = 3;
    game.trump = NO_TRUMP;
    game.declarer = EAST;
    game.vulnerability = VULN_EW;
    game.player_list[EAST].tricks_won = 6;
    game.player_list[WEST].tricks_won = 4;
    /* Add redouble to auction */
    game.bids[0] = (bid_t){EAST, BID_CALL, 3, NO_TRUMP};
    game.bids[1] = (bid_t){SOUTH, BID_DOUBLE, 0, NO_TRUMP};
    game.bids[2] = (bid_t){WEST, BID_REDOUBLE, 0, NO_TRUMP};
    game.bids[3] = (bid_t){NORTH, BID_PASS, 0, NO_TRUMP};
    game.bids[4] = (bid_t){EAST, BID_PASS, 0, NO_TRUMP};
    game.bids[5] = (bid_t){SOUTH, BID_PASS, 0, NO_TRUMP};
    game.bid_count = 6;

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 10);
    EXPECT_EQ(r.overtricks, 1);
    EXPECT_EQ(r.below_the_line, 400);
    EXPECT_EQ(r.overtrick_bonus, 400);
    EXPECT_EQ(r.insult_bonus, 50);
    EXPECT_EQ(r.game_bonus, 500);
    EXPECT_EQ(r.declarer_total, 1350);
}

TEST_F(GameTest, ScoreMinorSuitContract) {
    /* 5D by West, not vulnerable, undoubled, making 11 tricks.
     * Below the line: 5 × 20 = 100 (≥100 → game)
     * Game bonus: 300 (not-vul)
     * Total: 100 + 300 = 400 */
    game_init(&game);
    game.contract_level = 5;
    game.trump = DIAMOND;
    game.declarer = WEST;
    game.vulnerability = VULN_NONE;
    game.player_list[WEST].tricks_won = 7;
    game.player_list[EAST].tricks_won = 4;

    score_result_t r = game_calculate_score(&game);
    EXPECT_EQ(r.tricks_made, 11);
    EXPECT_EQ(r.overtricks, 0);
    EXPECT_EQ(r.below_the_line, 100);
    EXPECT_EQ(r.game_bonus, 300);
    EXPECT_EQ(r.declarer_total, 400);
}

// ============================================================================
// get_partner / get_next_player Tests
// ============================================================================

TEST(PartnerTest, NorthPartnerIsSouth) { EXPECT_EQ(get_partner(NORTH), SOUTH); }

TEST(PartnerTest, SouthPartnerIsNorth) { EXPECT_EQ(get_partner(SOUTH), NORTH); }

TEST(PartnerTest, EastPartnerIsWest) { EXPECT_EQ(get_partner(EAST), WEST); }

TEST(PartnerTest, WestPartnerIsEast) { EXPECT_EQ(get_partner(WEST), EAST); }

TEST(PartnerTest, PartnerIsSymmetric) {
    /* partner(partner(x)) == x for all directions */
    for (int d = 0; d < 4; d++)
        EXPECT_EQ(get_partner(get_partner((direction_t)d)), (direction_t)d);
}

TEST(NextPlayerTest, ClockwiseRotationNorth) {
    EXPECT_EQ(get_next_player(NORTH), EAST);
}

TEST(NextPlayerTest, ClockwiseRotationEast) {
    EXPECT_EQ(get_next_player(EAST), SOUTH);
}

TEST(NextPlayerTest, ClockwiseRotationSouth) {
    EXPECT_EQ(get_next_player(SOUTH), WEST);
}

TEST(NextPlayerTest, ClockwiseRotationWest) {
    EXPECT_EQ(get_next_player(WEST), NORTH);
}

TEST(NextPlayerTest, FourStepsReturnToSelf) {
    /* One full rotation: player ends up at starting position */
    for (int d = 0; d < 4; d++) {
        direction_t p = (direction_t)d;
        p = get_next_player(p);
        p = get_next_player(p);
        p = get_next_player(p);
        p = get_next_player(p);
        EXPECT_EQ(p, (direction_t)d);
    }
}

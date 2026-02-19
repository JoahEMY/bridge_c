/**
 * @file test_game.cpp
 * @brief GoogleTest suite for game.c (F11 Game Engine)
 */

#include <gtest/gtest.h>

extern "C" {
#include "core/game.h"
#include "core/card.h"
#include "core/player.h"
#include "core/type.h"
#include <stdlib.h>
#include <time.h>
}

// ============================================================================
// Test Fixture
// ============================================================================

class GameTest : public ::testing::Test {
protected:
    game_t game;

    void SetUp() override {
        srand(time(NULL));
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
    SUCCEED();  // Test passes if no crash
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
    
    // NORTH's turn, try to play as EAST
    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[EAST], card);
    
    EXPECT_FALSE(game_is_legal_move(&game, EAST, card));
}

TEST_F(GameTest, IsLegalMoveReturnsFalseForCardNotHeld) {
    game_init(&game);
    game.current_player = NORTH;
    
    card_t card = card_create(CLUB, ACE);
    // Don't add card to hand
    
    EXPECT_FALSE(game_is_legal_move(&game, NORTH, card));
}

TEST_F(GameTest, IsLegalMoveReturnsTrueForFirstCardOfTrick) {
    game_init(&game);
    game.current_player = NORTH;
    
    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);
    
    EXPECT_TRUE(game_is_legal_move(&game, NORTH, card));
}

TEST_F(GameTest, IsLegalMoveEnforcesFollowSuit) {
    game_init(&game);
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

// ============================================================================
// game_play_card Tests
// ============================================================================

TEST_F(GameTest, PlayCardRemovesCardFromHand) {
    game_init(&game);
    game.current_player = NORTH;
    
    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);
    
    EXPECT_EQ(hand_count(&game.player_list[NORTH].hand), 1);
    game_play_card(&game, NORTH, card);
    EXPECT_EQ(hand_count(&game.player_list[NORTH].hand), 0);
}

TEST_F(GameTest, PlayCardAddsCardToTrick) {
    game_init(&game);
    game.current_player = NORTH;
    
    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);
    game_play_card(&game, NORTH, card);
    
    EXPECT_TRUE(is_equal(game.current_trick.cards[NORTH], card));
}

TEST_F(GameTest, PlayCardAdvancesToNextPlayer) {
    game_init(&game);
    game.current_player = NORTH;
    
    card_t card = card_create(CLUB, ACE);
    player_add_card(&game.player_list[NORTH], card);
    game_play_card(&game, NORTH, card);
    
    EXPECT_EQ(game.current_player, EAST);
}

TEST_F(GameTest, PlayCardCompletesTrick) {
    game_init(&game);
    game.trump = NO_TRUMP;
    
    // Play 4 cards to complete trick
    card_t cards[4] = {
        card_create(CLUB, ACE),
        card_create(CLUB, KING),
        card_create(CLUB, QUEEN),
        card_create(CLUB, JACK)
    };
    
    for (int i = 0; i < 4; i++) {
        player_add_card(&game.player_list[i], cards[i]);
        game_play_card(&game, (direction_t)i, cards[i]);
    }
    
    // Trick should be cleared
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(game.current_trick.cards[i].id, -1);
    }
}

TEST_F(GameTest, PlayCardWinnerLeadsNextTrick) {
    game_init(&game);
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
    
    // Play trick
    game.current_trick.cards[NORTH] = card_create(CLUB, KING);
    game.current_trick.cards[EAST] = card_create(CLUB, ACE);
    game.current_trick.cards[SOUTH] = card_create(CLUB, QUEEN);
    game.current_trick.cards[WEST] = card_create(CLUB, JACK);
    
    EXPECT_EQ(game_trick_winner(&game), EAST);
}

TEST_F(GameTest, TrickWinnerReturnsTrumpOverNonTrump) {
    game_init(&game);
    game.trump = HEART;
    
    // Play trick with trump
    game.current_trick.cards[NORTH] = card_create(CLUB, ACE);
    game.current_trick.cards[EAST] = card_create(HEART, TWO); // Low trump
    game.current_trick.cards[SOUTH] = card_create(CLUB, KING);
    game.current_trick.cards[WEST] = card_create(CLUB, QUEEN);
    
    EXPECT_EQ(game_trick_winner(&game), EAST);
}

// ============================================================================
// game_is_finished Tests
// ============================================================================

TEST_F(GameTest, IsFinishedReturnsFalseAfterDeal) {
    game_init(&game);
    game_deal(&game);
    
    EXPECT_FALSE(game_is_finished(&game));
}

TEST_F(GameTest, IsFinishedReturnsTrueWhenAllHandsEmpty) {
    game_init(&game);
    // Don't deal - all hands empty
    
    EXPECT_TRUE(game_is_finished(&game));
}

// ============================================================================
// game_calculate_score Tests
// ============================================================================

TEST_F(GameTest, CalculateScoreReturnsNSTricksWon) {
    game_init(&game);
    
    game.player_list[NORTH].tricks_won = 7;
    game.player_list[SOUTH].tricks_won = 5;
    game.player_list[EAST].tricks_won = 1;
    game.player_list[WEST].tricks_won = 0;
    
    EXPECT_EQ(game_calculate_score(&game), 12); // 7 + 5
}

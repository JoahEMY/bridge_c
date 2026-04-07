/**
 * @file test_undo_redo.cpp
 * @brief GoogleTest suite for F13 Undo / Redo
 */

#include <gtest/gtest.h>

extern "C" {
#include "core/card.h"
#include "core/game.h"
#include "core/player.h"
}

/* ==========================================================================
 */
/* Helper: set up a play-phase game with known hands */
/* ==========================================================================
 */

/**
 * Build a heap-allocated game in PHASE_PLAY with simple hands.
 * NORTH has: SA SK SQ SJ … (13 spades)
 * EAST  has: HA HK HQ HJ … (13 hearts)
 * SOUTH has: DA DK DQ DJ … (13 diamonds)
 * WEST  has: CA CK CQ CJ … (13 clubs)
 *
 * All players are human by default. Trump = NO_TRUMP.
 */
static game_t *make_play_game(void) {
    game_t *g = game_new();
    g->phase = PHASE_PLAY;
    g->trump = NO_TRUMP;
    g->current_player = NORTH;

    for (int p = 0; p < 4; p++) {
        color_t suit = (color_t)p;
        for (int v = 0; v < 13; v++)
            player_add_card(&g->player_list[p],
                            card_create(suit, (value_t)(TWO + v)));
    }

    /* Snapshot initial hands (needed for save/load consistency) */
    for (int i = 0; i < 4; i++) g->initial_hands[i] = g->player_list[i].hand;

    return g;
}

/* ==========================================================================
 */
/* Tests */
/* ==========================================================================
 */

TEST(UndoRedoTest, UndoOnEmptyHistoryReturnsFalse) {
    game_t *g = game_new();
    EXPECT_FALSE(game_undo(&g));
    game_free(g);
}

TEST(UndoRedoTest, RedoOnEmptyFutureReturnsFalse) {
    game_t *g = game_new();
    EXPECT_FALSE(game_redo(&g));
    game_free(g);
}

TEST(UndoRedoTest, UndoSinglePlayCard) {
    game_t *g = make_play_game();

    card_t card = card_create(CLUB, ACE); /* NORTH has spades, not clubs */
    /* Give NORTH a club so it can play it */
    player_add_card(&g->player_list[NORTH], card);

    /* Snapshot hand before playing */
    int hand_before = hand_count(&g->player_list[NORTH].hand);
    direction_t player_before = g->current_player;

    ASSERT_TRUE(game_play_card(g, NORTH, card));

    /* Verify card was actually played */
    EXPECT_EQ(hand_count(&g->player_list[NORTH].hand), hand_before - 1);
    EXPECT_NE(g->current_player, player_before);

    /* Undo */
    ASSERT_TRUE(game_undo(&g));

    /* State should be restored */
    EXPECT_EQ(g->current_player, player_before);
    EXPECT_EQ(hand_count(&g->player_list[NORTH].hand), hand_before);
    EXPECT_TRUE(player_has_card(&g->player_list[NORTH], card));

    game_free(g);
}

TEST(UndoRedoTest, RedoAfterUndo) {
    game_t *g = make_play_game();

    card_t card = card_create(CLUB, ACE);
    player_add_card(&g->player_list[NORTH], card);

    ASSERT_TRUE(game_play_card(g, NORTH, card));
    direction_t after_play = g->current_player;

    ASSERT_TRUE(game_undo(&g));
    /* current_player should be back to NORTH */
    EXPECT_EQ(g->current_player, NORTH);

    ASSERT_TRUE(game_redo(&g));
    /* State should match the post-play state */
    EXPECT_EQ(g->current_player, after_play);
    EXPECT_FALSE(player_has_card(&g->player_list[NORTH], card));

    game_free(g);
}

TEST(UndoRedoTest, NewMoveAfterUndoClearsFuture) {
    game_t *g = make_play_game();

    /* Play card A */
    card_t cardA = card_create(CLUB, ACE);
    player_add_card(&g->player_list[NORTH], cardA);
    ASSERT_TRUE(game_play_card(g, NORTH, cardA));

    /* Undo */
    ASSERT_TRUE(game_undo(&g));

    /* Play a different card (B) instead */
    card_t cardB = card_create(CLUB, KING);
    player_add_card(&g->player_list[NORTH], cardB);
    ASSERT_TRUE(game_play_card(g, NORTH, cardB));

    /* Redo should now be impossible (future cleared by new move) */
    EXPECT_FALSE(game_redo(&g));

    game_free(g);
}

TEST(UndoRedoTest, UndoSkipsAIPlayers) {
    game_t *g = make_play_game();

    /* Make EAST, SOUTH, WEST into AI players */
    g->player_list[EAST].is_ai = true;
    g->player_list[SOUTH].is_ai = true;
    g->player_list[WEST].is_ai = true;
    /* NORTH is human (default) */

    /* NORTH leads a club (NORTH has clubs) */
    card_t ncard = card_create(CLUB, ACE);
    ASSERT_TRUE(game_play_card(g, NORTH, ncard));
    EXPECT_EQ(g->current_player, EAST);

    /* EAST (AI) plays a diamond */
    card_t ecard = card_create(DIAMOND, ACE);
    ASSERT_TRUE(game_play_card(g, EAST, ecard));

    /* SOUTH (AI) plays a heart */
    card_t scard = card_create(HEART, ACE);
    ASSERT_TRUE(game_play_card(g, SOUTH, scard));

    /* WEST (AI) plays a spade */
    card_t wcard = card_create(SPADE, ACE);
    ASSERT_TRUE(game_play_card(g, WEST, wcard));

    /* Trick completed. NORTH (CLUB ACE, leader at NO_TRUMP) should win. */
    /* Now it's NORTH's turn again */
    ASSERT_EQ(g->current_player, NORTH);

    /* Undo should skip all AI moves and return to NORTH's previous turn */
    ASSERT_TRUE(game_undo(&g));
    EXPECT_EQ(g->current_player, NORTH);
    /* NORTH should have the Ace of Clubs back in hand */
    EXPECT_TRUE(player_has_card(&g->player_list[NORTH], ncard));
    /* The trick should not have been played yet */
    EXPECT_EQ(g->played_trick_count, 0);

    game_free(g);
}

TEST(UndoRedoTest, RedoSkipsAIPlayers) {
    game_t *g = make_play_game();

    g->player_list[EAST].is_ai = true;
    g->player_list[SOUTH].is_ai = true;
    g->player_list[WEST].is_ai = true;

    /* Play a full trick: N(CLUB), E(DIAMOND, AI), S(HEART, AI), W(SPADE, AI) */
    card_t ncard = card_create(CLUB, ACE);
    ASSERT_TRUE(game_play_card(g, NORTH, ncard));
    card_t ecard = card_create(DIAMOND, ACE);
    ASSERT_TRUE(game_play_card(g, EAST, ecard));
    card_t scard = card_create(HEART, ACE);
    ASSERT_TRUE(game_play_card(g, SOUTH, scard));
    card_t wcard = card_create(SPADE, ACE);
    ASSERT_TRUE(game_play_card(g, WEST, wcard));

    int tricks_after = g->played_trick_count;

    /* Undo (skips AI) → back to NORTH before the trick */
    ASSERT_TRUE(game_undo(&g));
    EXPECT_EQ(g->current_player, NORTH);

    /* Redo (skips AI) → back to post-trick state */
    ASSERT_TRUE(game_redo(&g));
    EXPECT_EQ(g->current_player, NORTH);
    EXPECT_EQ(g->played_trick_count, tricks_after);

    game_free(g);
}

TEST(UndoRedoTest, MultipleUndoRedo) {
    game_t *g = make_play_game();

    /* Play two cards from the same trick (NORTH then EAST) */
    card_t n_card = card_create(CLUB, ACE);
    card_t e_card = card_create(DIAMOND, ACE);

    ASSERT_TRUE(game_play_card(g, NORTH, n_card));
    ASSERT_TRUE(game_play_card(g, EAST, e_card));
    EXPECT_EQ(g->current_player, SOUTH);

    /* Undo twice */
    ASSERT_TRUE(game_undo(&g));
    EXPECT_EQ(g->current_player, EAST);
    ASSERT_TRUE(game_undo(&g));
    EXPECT_EQ(g->current_player, NORTH);

    /* Redo twice */
    ASSERT_TRUE(game_redo(&g));
    EXPECT_EQ(g->current_player, EAST);
    ASSERT_TRUE(game_redo(&g));
    EXPECT_EQ(g->current_player, SOUTH);

    game_free(g);
}

TEST(UndoRedoTest, GameFreeWithChains) {
    /* Ensure game_free doesn't crash/leak with populated chains.
     * (Valgrind to be used separately to verify no leaks.) */
    game_t *g = make_play_game();

    card_t c1 = card_create(CLUB, ACE);
    card_t c2 = card_create(DIAMOND, ACE);

    ASSERT_TRUE(game_play_card(g, NORTH, c1));
    ASSERT_TRUE(game_play_card(g, EAST, c2));

    /* Undo once to create a future chain */
    ASSERT_TRUE(game_undo(&g));

    /* game_free should handle both history and future chains */
    game_free(g);
    SUCCEED(); /* If we reach here, no crash */
}

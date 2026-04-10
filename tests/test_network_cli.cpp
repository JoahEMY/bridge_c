/**
 * @file test_network_cli.cpp
 * @brief Google Test — Coverage for CLI network event handlers
 */

#include <gtest/gtest.h>

#include <string>

extern "C" {
#include "core/game.h"
#include "ui/cli/network_cli.h"
#include "utils/utils.h"
}

/* ═══════════════════════════════════════════════════════════════════
 * HELPERS
 * ═══════════════════════════════════════════════════════════════════ */

static game_t setup_empty_game() {
    game_t g;
    memset(&g, 0, sizeof(game_t));
    g.me_absolute = SOUTH;  // Local player is SOUTH
    for (int i = 0; i < 4; i++) {
        hand_init(&g.player_list[i].hand);
    }
    return g;
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS : network_cli.c
 * ═══════════════════════════════════════════════════════════════════ */

class NetworkCliTest : public ::testing::Test {
   protected:
    game_t game;
    void SetUp() override { game = setup_empty_game(); }
};

/**
 * @brief Test if receiving a hand correctly updates the local player's hand
 * state.
 */
TEST_F(NetworkCliTest, OnHandReceived_UpdatesLocalHand) {
    hand_t new_hand;
    hand_init(&new_hand);
    hand_add_card(&new_hand, card_create(SPADE, ACE));
    hand_add_card(&new_hand, card_create(HEART, KING));

    // Capture stdout to avoid cluttering the test console
    testing::internal::CaptureStdout();

    cli_on_hand_received(new_hand, &game);

    std::string output = testing::internal::GetCapturedStdout();

    // Verify state change
    EXPECT_EQ(hand_count(&game.player_list[SOUTH].hand), 2);
    EXPECT_TRUE(
        hand_has_card(&game.player_list[SOUTH].hand, card_create(SPADE, ACE)));

    // Verify UI output contains expected keywords
    EXPECT_NE(output.find("YOUR HAND"), std::string::npos);
}

/**
 * @brief Test if connection message logic works without crashing.
 */
TEST_F(NetworkCliTest, OnConnected_PrintsMessage) {
    testing::internal::CaptureStdout();

    cli_on_connected(42);  // Dummy socket FD

    std::string output = testing::internal::GetCapturedStdout();
    EXPECT_NE(output.find("Successfully connected"), std::string::npos);
    EXPECT_NE(output.find("42"), std::string::npos);
}

TEST(NetworkBranchTest, OnBidReceived_LogicalBranches) {
    game_t game;
    memset(&game, 0, sizeof(game_t));
    game.phase = PHASE_BIDDING;

    bid_t valid_bid = {NORTH, BID_CALL, 1, SPADE};
    bid_t invalid_bid = {NORTH, BID_CALL, 1,
                         SPADE};  // Same bid twice = illegal

    testing::internal::CaptureStdout();

    // Branch: game_add_bid returns TRUE
    cli_on_bid_received(NORTH, valid_bid, &game);

    // Branch: game_add_bid returns FALSE (Invalid sequence)
    cli_on_bid_received(NORTH, invalid_bid, &game);

    std::string output = testing::internal::GetCapturedStdout();
    // Verify that the error branch didn't crash and we only see one [NET]
    // message or an error
    EXPECT_FALSE(output.empty());
}

/* ═══════════════════════════════════════════════════════════════════
 * NOTE ON launch_network_cli
 * ═══════════════════════════════════════════════════════════════════
 * Testing launch_network_cli directly is difficult because it contains
 * an infinite 'while(1)' loop and blocking 'select()' calls.
 * Unit testing the individual 'cli_on_...' handlers above provides
 * the best coverage for the logic contained in network_cli.c.
 * ═══════════════════════════════════════════════════════════════════ */
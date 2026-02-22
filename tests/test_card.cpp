/**
 * @file test_card.cpp
 * @brief Tests for card.c functions (F11)
 */

#include <gtest/gtest.h>

extern "C" {
    #include "core/card.h"
    #include "core/type.h"
}

// ============================================================================
// Test card_create
// ============================================================================

TEST(CardTest, CreateCardAssignsCorrectValues) {
    card_t card = card_create(HEART, ACE);
    ASSERT_EQ(card.color, HEART);
    ASSERT_EQ(card.value, ACE);
}

TEST(CardTest, CreateCardAssignsUniqueIDs) {
    card_t c1 = card_create(CLUB, TWO);       // ID = 0*13 + (2-2) = 0
    card_t c2 = card_create(DIAMOND, THREE);  // ID = 1*13 + (3-2) = 14
    card_t c3 = card_create(SPADE, ACE);      // ID = 3*13 + (14-2) = 51
    
    ASSERT_EQ(c1.id, 0);
    ASSERT_EQ(c2.id, 14);
    ASSERT_EQ(c3.id, 51);
    
    // All IDs should be unique
    ASSERT_NE(c1.id, c2.id);
    ASSERT_NE(c2.id, c3.id);
}

// ============================================================================
// Test is_equal
// ============================================================================

TEST(CardTest, IsEqualReturnsTrueForSameCard) {
    card_t c1 = card_create(HEART, ACE);
    card_t c2 = card_create(HEART, ACE);
    ASSERT_TRUE(is_equal(c1, c2));
}

TEST(CardTest, IsEqualReturnsFalseForDifferentCards) {
    card_t c1 = card_create(HEART, ACE);
    card_t c2 = card_create(HEART, KING);
    card_t c3 = card_create(SPADE, ACE);
    
    ASSERT_FALSE(is_equal(c1, c2));  // Same color, different value
    ASSERT_FALSE(is_equal(c1, c3));  // Different color, same value
}

// ============================================================================
// Test value_is_superior
// ============================================================================

TEST(CardTest, ValueIsSuperiorComparesCorrectly) {
    card_t ace = card_create(SPADE, ACE);
    card_t king = card_create(SPADE, KING);
    card_t two = card_create(HEART, TWO);
    
    ASSERT_TRUE(value_is_superior(ace, king));   // Ace > King
    ASSERT_TRUE(value_is_superior(king, two));   // King > Two
    ASSERT_FALSE(value_is_superior(king, ace));  // King < Ace
    ASSERT_FALSE(value_is_superior(two, king));  // Two < King
}

TEST(CardTest, ValueIsSuperiorIgnoresColor) {
    card_t ace_heart = card_create(HEART, ACE);
    card_t king_spade = card_create(SPADE, KING);
    
    ASSERT_TRUE(value_is_superior(ace_heart, king_spade));
}

// ============================================================================
// Test best_card (Bridge rules)
// ============================================================================

TEST(CardTest, BestCardTrumpBeatsNonTrump) {
    card_t non_trump = card_create(SPADE, ACE);     // Highest non-trump
    card_t trump_low = card_create(HEART, TWO);     // Lowest trump
    
    // Trump is HEART
    ASSERT_FALSE(best_card(non_trump, trump_low, HEART));  // trump_low wins
}

TEST(CardTest, BestCardHigherTrumpWins) {
    card_t trump_low = card_create(HEART, FIVE);
    card_t trump_high = card_create(HEART, ACE);
    
    ASSERT_FALSE(best_card(trump_low, trump_high, HEART));  // trump_high wins
    ASSERT_TRUE(best_card(trump_high, trump_low, HEART));   // trump_high wins
}

TEST(CardTest, BestCardSameColorHigherWins) {
    card_t spade_king = card_create(SPADE, KING);
    card_t spade_ace = card_create(SPADE, ACE);
    
    // No trump (or trump is HEART)
    ASSERT_FALSE(best_card(spade_king, spade_ace, HEART));  // Ace wins
    ASSERT_TRUE(best_card(spade_ace, spade_king, HEART));   // Ace wins
}

TEST(CardTest, BestCardFirstCardWinsIfDifferentColors) {
    card_t spade = card_create(SPADE, KING);
    card_t diamond = card_create(DIAMOND, ACE);  // Higher value but different color
    
    // No trump involved
    ASSERT_TRUE(best_card(spade, diamond, HEART));  // First card (spade) wins
}

TEST(CardTest, BestCardNoTrumpScenario) {
    card_t club_ace = card_create(CLUB, ACE);
    card_t club_king = card_create(CLUB, KING);
    
    // No trump in the game
    ASSERT_TRUE(best_card(club_ace, club_king, NO_TRUMP));
}

// ============================================================================
// Edge cases
// ============================================================================

TEST(CardTest, BestCardWithAllTrumps) {
    // All 4 cards are trump
    card_t trump1 = card_create(HEART, JACK);
    card_t trump2 = card_create(HEART, QUEEN);
    
    ASSERT_FALSE(best_card(trump1, trump2, HEART));  // Queen wins
}

TEST(CardTest, CreateAllCards) {
    // Verify we can create all 52 cards with unique IDs
    int ids[52] = {0};
    
    for (int c = CLUB; c <= SPADE; c++) {
        for (int v = TWO; v <= ACE; v++) {
            card_t card = card_create((color_t)c, (value_t)v);
            ASSERT_GE(card.id, 0);
            ASSERT_LT(card.id, 52);
            ids[card.id]++;
        }
    }
    
    // All IDs should be used exactly once
    for (int i = 0; i < 52; i++) {
        ASSERT_EQ(ids[i], 1) << "ID " << i << " is not unique";
    }
}

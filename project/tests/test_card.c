/**
 * @file test_card.c
 * @brief Tests unitaires pour les cartes et mains
 */

#include <stdio.h>
#include <assert.h>
#include "core/card.h"
#include "core/game.h"

#define TEST(name) printf("Test: %s... ", #name)
#define PASS() printf("OK\n")

// ============================================================================
// Tests des cartes
// ============================================================================

void test_card_create(void) {
    TEST(card_create);
    
    card_t card = card_create(SPADE, ACE);
    assert(card.color == SPADE);
    assert(card.value == ACE);
    
    PASS();
}

void test_card_to_bit(void) {
    TEST(card_to_bit);
    
    assert(card_to_bit(TWO) == 0x0001);   // bit 0
    assert(card_to_bit(THREE) == 0x0002); // bit 1
    assert(card_to_bit(ACE) == 0x1000);   // bit 12
    
    PASS();
}

// ============================================================================
// Tests des mains (bitboard)
// ============================================================================

void test_hand_operations(void) {
    TEST(hand_operations);
    
    hand_t hand;
    hand_init(&hand);
    
    // Main vide
    assert(hand_count(&hand) == 0);
    
    // Ajouter des cartes
    card_t as_pique = card_create(SPADE, ACE);
    card_t roi_coeur = card_create(HEART, KING);
    
    hand_add_card(&hand, as_pique);
    assert(hand_count(&hand) == 1);
    assert(hand_has_card(&hand, as_pique));
    assert(hand_has_color(&hand, SPADE));
    
    hand_add_card(&hand, roi_coeur);
    assert(hand_count(&hand) == 2);
    assert(hand_has_card(&hand, roi_coeur));
    
    // Retirer une carte
    hand_remove_card(&hand, as_pique);
    assert(hand_count(&hand) == 1);
    assert(!hand_has_card(&hand, as_pique));
    assert(!hand_has_color(&hand, SPADE));
    
    PASS();
}

void test_hand_full_suit(void) {
    TEST(hand_full_suit);
    
    hand_t hand;
    hand_init(&hand);
    
    // Ajouter les 13 piques
    for (int v = TWO; v <= ACE; v++) {
        hand_add_card(&hand, card_create(SPADE, (value_t)v));
    }
    
    assert(hand_count(&hand) == 13);
    assert(hand.spades == 0x1FFF); // 13 bits à 1
    
    PASS();
}

// ============================================================================
// Tests de distribution
// ============================================================================

void test_game_deal(void) {
    TEST(game_deal);
    
    game_state_t state;
    game_init(&state);
    game_deal(&state);
    
    // Chaque joueur doit avoir 13 cartes
    for (int i = 0; i < 4; i++) {
        assert(hand_count(&state.hands[i]) == 13);
    }
    
    // Total = 52 cartes
    int total = 0;
    for (int i = 0; i < 4; i++) {
        total += hand_count(&state.hands[i]);
    }
    assert(total == 52);
    
    PASS();
}

// ============================================================================
// Tests de validation des coups
// ============================================================================

void test_valid_play(void) {
    TEST(valid_play);
    
    game_state_t state;
    game_init(&state);
    
    // Setup manuel pour test
    hand_init(&state.hands[NORTH]);
    hand_add_card(&state.hands[NORTH], card_create(SPADE, ACE));
    hand_add_card(&state.hands[NORTH], card_create(HEART, KING));
    
    state.current_player = NORTH;
    state.phase = PHASE_PLAYING;
    
    // Le joueur peut jouer ses cartes
    assert(game_is_valid_play(&state, NORTH, card_create(SPADE, ACE)));
    assert(game_is_valid_play(&state, NORTH, card_create(HEART, KING)));
    
    // Le joueur ne peut pas jouer une carte qu'il n'a pas
    assert(!game_is_valid_play(&state, NORTH, card_create(CLUB, TWO)));
    
    // Ce n'est pas le tour de EAST
    assert(!game_is_valid_play(&state, EAST, card_create(SPADE, ACE)));
    
    PASS();
}

// ============================================================================
// Main
// ============================================================================

int main(void) {
    printf("=== Tests Bridge Core ===\n\n");
    
    // Tests cartes
    test_card_create();
    test_card_to_bit();
    
    // Tests mains
    test_hand_operations();
    test_hand_full_suit();
    
    // Tests jeu
    test_game_deal();
    test_valid_play();
    
    printf("\n=== Tous les tests passent! ===\n");
    return 0;
}

/**
 * @file card.c
 * @brief Implémentation des fonctions de manipulation de cartes
 * @todo Implémenter les fonctions
 */

#include "core/card.h"
#include <string.h>

// ============================================================================
// Création et conversion
// ============================================================================

card_t card_create(color_t color, value_t value) {
    // TODO: À implémenter
    (void)color; (void)value;
    return (card_t){ 0 };
}

suit_bitboard_t card_to_bit(value_t value) {
    // TODO: À implémenter
    (void)value;
    return 0;
}

bool is_equal(card_t card1, card_t card2){
    // TODO: À implémenter
    (void)color; (void)value;
    return (card_t){ 0 };
}

bool value_is_superior(card_t card1, card_t card2){
    // TODO: À implémenter
    (void)color; (void)value;
    return (card_t){ 0 };
}

bool best_card(card_t card1, card_t card2, color_t trump){
    // TODO: À implémenter
    (void)color; (void)value;
    return (card_t){ 0 };
}

// ============================================================================
// Manipulation des mains (bitboards)
// ============================================================================

void hand_init(hand_t *hand) {
    // TODO: À implémenter
    (void)hand;
}

void hand_add_card(hand_t *hand, card_t card) {
    // TODO: À implémenter
    (void)hand; (void)card;
}

void hand_remove_card(hand_t *hand, card_t card) {
    // TODO: À implémenter
    (void)hand; (void)card;
}

bool hand_has_card(const hand_t *hand, card_t card) {
    // TODO: À implémenter
    (void)hand; (void)card;
    return false;
}

bool hand_has_color(const hand_t *hand, color_t color) {
    // TODO: À implémenter
    (void)hand; (void)color;
    return false;
}

int hand_count(const hand_t *hand) {
    // TODO: À implémenter
    (void)hand;
    return 0;
}

// ============================================================================
// Affichage
// ============================================================================

const char* color_to_string(color_t color) {
    // TODO: À implémenter
    (void)color;
    return "?";
}

char value_to_char(value_t value) {
    // TODO: À implémenter
    (void)value;
    return '?';
}

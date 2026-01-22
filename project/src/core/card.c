/**
 * @file card.c
 * @brief Implémentation des fonctions de manipulation de cartes
 */

#include "core/card.h"
#include <string.h>

// ============================================================================
// Création et conversion
// ============================================================================

card_t card_create(color_t color, value_t value) {
    return (card_t){ .color = color, .value = value };
}

suit_bitboard_t card_to_bit(value_t value) {
    // value va de 2 (TWO) à 14 (ACE)
    // On décale de (value - 2) pour avoir bit 0 = 2, bit 12 = As
    return (suit_bitboard_t)(1 << (value - TWO));
}

// ============================================================================
// Manipulation des mains (bitboards)
// ============================================================================

void hand_init(hand_t *hand) {
    hand->spades = 0;
    hand->hearts = 0;
    hand->diamonds = 0;
    hand->clubs = 0;
}

static suit_bitboard_t* get_suit_ptr(hand_t *hand, color_t color) {
    switch (color) {
        case SPADE:   return &hand->spades;
        case HEART:   return &hand->hearts;
        case DIAMOND: return &hand->diamonds;
        case CLUB:    return &hand->clubs;
        default:      return NULL;
    }
}

static suit_bitboard_t get_suit(const hand_t *hand, color_t color) {
    switch (color) {
        case SPADE:   return hand->spades;
        case HEART:   return hand->hearts;
        case DIAMOND: return hand->diamonds;
        case CLUB:    return hand->clubs;
        default:      return 0;
    }
}

void hand_add_card(hand_t *hand, card_t card) {
    suit_bitboard_t *suit = get_suit_ptr(hand, card.color);
    if (suit) {
        *suit |= card_to_bit(card.value);
    }
}

void hand_remove_card(hand_t *hand, card_t card) {
    suit_bitboard_t *suit = get_suit_ptr(hand, card.color);
    if (suit) {
        *suit &= ~card_to_bit(card.value);
    }
}

bool hand_has_card(const hand_t *hand, card_t card) {
    suit_bitboard_t suit = get_suit(hand, card.color);
    return (suit & card_to_bit(card.value)) != 0;
}

bool hand_has_color(const hand_t *hand, color_t color) {
    return get_suit(hand, color) != 0;
}

// Population count - compte les bits à 1
static int popcount16(uint16_t x) {
    int count = 0;
    while (x) {
        count += x & 1;
        x >>= 1;
    }
    return count;
}

int hand_count(const hand_t *hand) {
    return popcount16(hand->spades) +
           popcount16(hand->hearts) +
           popcount16(hand->diamonds) +
           popcount16(hand->clubs);
}

// ============================================================================
// Affichage
// ============================================================================

const char* color_to_string(color_t color) {
    switch (color) {
        case CLUB:     return "Trèfle";
        case DIAMOND:  return "Carreau";
        case HEART:    return "Cœur";
        case SPADE:    return "Pique";
        case NO_TRUMP: return "Sans-Atout";
        default:       return "?";
    }
}

char value_to_char(value_t value) {
    switch (value) {
        case TWO:   return '2';
        case THREE: return '3';
        case FOUR:  return '4';
        case FIVE:  return '5';
        case SIX:   return '6';
        case SEVEN: return '7';
        case EIGHT: return '8';
        case NINE:  return '9';
        case TEN:   return 'T';
        case JACK:  return 'J';
        case QUEEN: return 'Q';
        case KING:  return 'K';
        case ACE:   return 'A';
        default:    return '?';
    }
}

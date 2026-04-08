/**
 * @file card.c
 * @brief Implementation of card manipulation functions
 */

#include "core/card.h"
#include <string.h>

/* ============================================================================
 * Creation and conversion
 * ============================================================================
 */

card_t
card_create (color_t color, value_t value)
{
  card_t card;
  card.color = color;
  card.value = value;
  card.id = color * 13 + (value - 2); /* Unique ID: 0-51 */
  return card;
}

/* ============================================================================
 * Comparison functions
 * ============================================================================
 */

bool
card_is_equal (card_t card1, card_t card2)
{
  return card1.id == card2.id;
}

bool
card_value_superior (card_t card1, card_t card2)
{
  return card1.value > card2.value;
}

bool
card_best (card_t card1, card_t card2, color_t trump)
{
  /* Determine which card wins according to Bridge rules.
   * trump is the trump suit for this game.
   * Note: This function assumes card1 was played first. */

  /* If card2 is trump and card1 is not → card2 wins */
  if (card2.color == trump && card1.color != trump)
    return false; /* card2 wins */

  /* If card1 is trump and card2 is not → card1 wins */
  if (card1.color == trump && card2.color != trump)
    return true; /* card1 wins */

  /* Both trump or both same color → higher value wins */
  if (card1.color == card2.color)
    return card_value_superior (card1, card2);

  /* Different colors, neither trump → first card wins (card1) */
  return true;
}

/* ============================================================================
 * Bitboard functions
 * ============================================================================
 */

suit_bitboard_t
card_to_bit (value_t value)
{
  return (suit_bitboard_t)1 << (value - 2);
}

void
hand_init (hand_t *hand)
{
  for (int i = 0; i < 4; i++)
    {
      hand->suits[i] = 0;
    }
}

void
hand_add_card (hand_t *hand, card_t card)
{
  hand->suits[card.color] |= card_to_bit (card.value);
}

void
hand_remove_card (hand_t *hand, card_t card)
{
  hand->suits[card.color] &= ~card_to_bit (card.value);
}

bool
hand_has_card (const hand_t *hand, card_t card)
{
  return (hand->suits[card.color] & card_to_bit (card.value)) != 0;
}

bool
hand_has_color (const hand_t *hand, color_t color)
{
  return hand->suits[color] != 0;
}

int
hand_count (const hand_t *hand)
{
  int total = 0;
  for (int i = 0; i < 4; i++)
    {
      total += __builtin_popcount (hand->suits[i]);
    }
  return total;
}

int
hand_count_suit (const hand_t *hand, color_t suit)
{
  return __builtin_popcount (hand->suits[suit]);
}

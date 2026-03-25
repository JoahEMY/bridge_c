/**
 * @file sort.c
 * @brief Implementation of shuffle algorithms (F7).
 * @details Implements Fisher-Yates (uniform) and naive (biased) shuffles.
 */

#include "core/sort.h"
#include "core/card.h"
#include "core/random.h"

/**
 * @brief Naive shuffle algorithm.
 * @details Swaps each card with a random card from the entire deck.
 *          This creates a biased distribution (not all permutations equally
 * likely). Included for educational comparison with Fisher-Yates.
 */
void
naive_shuffle (card_t deck[52], unsigned int seed)
{
  if (seed != 0)
    random_init (seed);

  for (int i = 0; i < 52; i++)
    {
      /* Pick random index from entire deck */
      int j = random_int (0, 51);

      /* Swap cards */
      card_t temp = deck[i];
      deck[i] = deck[j];
      deck[j] = temp;
    }
}

/**
 * @brief Fisher-Yates shuffle algorithm (modern version).
 * @details Backward iteration ensures uniform distribution.
 *          Each permutation has exactly 1/52! probability.
 *          This is the CORRECT way to shuffle cards.
 */
void
fisher_yates_shuffle (card_t deck[52], unsigned int seed)
{
  if (seed != 0)
    random_init (seed);

  /* Iterate backward from last element */
  for (int i = 51; i > 0; i--)
    {
      /* Pick random index from 0 to i (inclusive) */
      int j = random_int (0, i);

      /* Swap deck[i] with deck[j] */
      card_t temp = deck[i];
      deck[i] = deck[j];
      deck[j] = temp;
    }
}
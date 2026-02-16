/**
 * @file sort.c
 * @brief Implementation of shuffle algorithms (F7)
 */

#include "core/sort.h"
#include "core/card.h"
#include "core/random.h"
#include <stdlib.h>

/**
 * @brief Naive shuffle algorithm
 * @param deck Array of 52 cards to shuffle
 * @param random_seed Seed for RNG (0 = use default)
 * @return EXIT_SUCCESS on success, EXIT_FAILURE on error
 * @todo Implement full naive sort for F7
 */
int
naive_sort (card_t deck[52], int random_seed)
{
  (void)deck;
  (void)random_seed;
  // TODO F7: Implement naive shuffle
  return EXIT_SUCCESS;
}

/**
 * @brief Fisher-Yates shuffle algorithm (modern variant)
 * @param deck Array of 52 cards to shuffle
 * @param random_seed Seed for RNG (0 = use global state)
 * @return EXIT_SUCCESS on success, EXIT_FAILURE on error
 * 
 * Implements the Donald Knuth modern Fisher-Yates shuffle.
 * For F11, basic implementation using rand(). Full F7 will use
 * configurable RNG.
 */
int
fisher_yates_sort (card_t deck[52], int random_seed)
{
  (void)random_seed; // F7 will use seed_random() before calling

  // Fisher-Yates: iterate from end to start
  for (int i = 51; i > 0; i--)
    {
      // Pick random index between 0 and i (inclusive)
      int j = rand () % (i + 1);

      // Swap deck[i] with deck[j]
      card_t temp = deck[i];
      deck[i] = deck[j];
      deck[j] = temp;
    }

  return EXIT_SUCCESS;
}
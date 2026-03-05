/**
 * @file sort.h
 * @brief Shuffle algorithms for card deck (F7).
 */

#ifndef SORT_H
#define SORT_H

#include "card.h"
#include "random.h"
#include "type.h"

/**
 * @brief Naive shuffle algorithm (for comparison).
 * @details Swaps each card with a random card in the entire deck.
 *          NOT uniformly distributed - included for educational comparison.
 *          Time complexity: O(n).
 * @param deck Array of 52 cards to shuffle.
 * @param seed Seed for random number generator.
 */
void naive_shuffle (card_t deck[52], unsigned int seed);

/**
 * @brief Fisher-Yates shuffle algorithm (Knuth shuffle).
 * @details Modern Fisher-Yates with backward iteration.
 *          Guarantees uniform distribution of all permutations.
 *          Time complexity: O(n), Space complexity: O(1).
 * @param deck Array of 52 cards to shuffle.
 * @param seed Seed for random number generator.
 */
void fisher_yates_shuffle (card_t deck[52], unsigned int seed);

#endif // SORT_H
/**
 * @file sort.h
 * @brief sort function.
 */

#ifndef SORT_H
#define SORT_H

#include "card.h"
#include "random.h"
#include "type.h"

/**
 * @brief sort using random on every card
 */

int naive_sort (card_t deck[52], int random_seed);

/**
 * @brief sort using random follow fisher-yates algorithm
 */
int fisher_yates_sort (card_t deck[52], int random_seed);

#endif // SORT_H
/**
 * @file card.h
 * @brief Card structure and related definitions.
 */

#ifndef CARD_H
#define CARD_H

#include "type.h"

typedef struct card {
    color_t color;
    value_t value;
    int id; /** Unique identifier (0-51) for fast indexing (color * 13 + (value-2)). */
} card_t;

#endif /* CARD_H */
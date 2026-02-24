#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "core/card.h"
#include "core/player.h"
#include "core/type.h"

extern const char *S_CLUB;
extern const char *S_DIAMOND;
extern const char *S_HEART;
extern const char *S_SPADE;

int support_utf8 (void);
void init_symbols (void);

char *direction_to_string (direction_t direction);
const char *color_to_string (color_t color);
char *value_to_string (value_t value);
void print_hand (hand_t hand);
void print_card (card_t card);

int parse_card (char *play, card_t *played_card);

#endif // UTILS_H
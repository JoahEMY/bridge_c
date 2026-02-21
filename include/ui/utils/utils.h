#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/card.h"
#include "core/type.h"

char *direction_to_string (direction_t direction);
char *hand_to_string (hand_t);
char *card_to_string (card_t);

#endif // UTILS_H
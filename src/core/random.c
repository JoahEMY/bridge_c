/**
 * @file random.c
 * @brief Génére des nombres pseudo-aléatoire (F6)
 */

#include "core/random.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>

int random_default() {
    return rand();
}

int random_time_sys() {
    return (int)time(NULL);
}

int rand_number(int seed) {
    switch (seed) {
        case 0:
            return random_default();
        case 1:
            return random_time_sys();
        default:
            return random_default();
    }
}
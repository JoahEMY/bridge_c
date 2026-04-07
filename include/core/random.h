/**
 * @file random.h
 * @brief Random number generator with seed support (F6).
 * @note Implementation meets rule F6
 */

#ifndef RANDOM_H
#define RANDOM_H

/**
 * @brief Initialize random number generator with seed.
 * @param seed Seed value (0 = use default/time-based).
 * @return The seed actually used for initialization.
 */
unsigned int random_init (unsigned int seed);

/**
 * @brief Generate random integer in range [min, max] inclusive.
 * @param min Minimum value.
 * @param max Maximum value.
 * @return Random integer in [min, max].
 */
int random_int (int min, int max);

#endif // RANDOM_H
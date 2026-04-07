/**
 * @file random.h
 * @brief Random number generator with Mersenne Twister MT19937 (F6).
 *
 * Provides high-quality pseudo-random number generation using the MT19937
 * algorithm with a period of 2^19937-1. The random_int() function uses
 * rejection sampling to guarantee perfectly uniform distribution.
 *
 * @note MT19937 provides excellent statistical uniformity for simulations
 *       and games, but is NOT cryptographically secure. An observer who
 *       collects 624 consecutive outputs can predict all future values.
 *       For cryptographic purposes, use a CSPRNG (e.g., ChaCha20).
 */

#ifndef RANDOM_H
#define RANDOM_H

/**
 * @brief Initialize random number generator with seed.
 *
 * Uses MT19937 (Mersenne Twister) internally. If seed is 0, a seed is
 * generated from the current time and process ID.
 *
 * @param seed Seed value (0 = use default/time-based).
 * @return The seed actually used for initialization.
 */
unsigned int random_init (unsigned int seed);

/**
 * @brief Generate random integer in range [min, max] inclusive.
 *
 * Uses rejection sampling to eliminate modulo bias entirely.
 * Every value in [min, max] has exactly 1/(max-min+1) probability.
 *
 * @param min Minimum value (inclusive).
 * @param max Maximum value (inclusive).
 * @return Random integer uniformly distributed in [min, max].
 */
int random_int (int min, int max);

#endif /* RANDOM_H */

/**
 * @file random.c
 * @brief Random number generator with proper seeding (F6).
 * @note F6 TODO by Gregory
 */

#include "core/random.h"
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/**
 * @brief Initialize random number generator.
 * @param seed Seed value. If 0, uses time(NULL) ^ getpid() for variety.
 */
unsigned int
random_init (unsigned int seed)
{
  if (seed == 0)
    {
      /* Default: combine time and process ID for better randomness */
      seed = (unsigned int)(time (NULL) ^ getpid ());
    }
  srand (seed);
  return seed;
}

/**
 * @brief Generate random integer in range [min, max] inclusive.
 * @param min Minimum value.
 * @param max Maximum value.
 * @return Random integer in [min, max].
 */
int
random_int (int min, int max)
{
  if (min > max)
    {
      /* Swap if arguments are reversed */
      int temp = min;
      min = max;
      max = temp;
    }

  /* Generate random number in range using modulo with proper distribution */
  return min + (rand () % (max - min + 1));
}
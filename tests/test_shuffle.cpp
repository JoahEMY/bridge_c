/**
 * @file test_shuffle.cpp
 * @brief Statistical tests for shuffle algorithms (F7).
 */

#include <gtest/gtest.h>

extern "C"
{
#include "core/card.h"
#include "core/random.h"
#include "core/sort.h"
}

#include <cmath>
#include <map>

// ============================================================================
// Basic functionality tests
// ============================================================================

TEST (ShuffleTest, FisherYatesPreservesAllCards)
{
  card_t deck[52];
  int index = 0;

  /* Create standard deck */
  for (int color = CLUB; color <= SPADE; color++)
    {
      for (int value = TWO; value <= ACE; value++)
        {
          deck[index++] = card_create ((color_t)color, (value_t)value);
        }
    }

  /* Shuffle */
  fisher_yates_shuffle (deck, 42);

  /* Verify all 52 cards present (check IDs) */
  bool found[52] = { false };
  for (int i = 0; i < 52; i++)
    {
      int id = deck[i].id;
      ASSERT_GE (id, 0);
      ASSERT_LT (id, 52);
      ASSERT_FALSE (found[id]) << "Duplicate card ID: " << id;
      found[id] = true;
    }

  /* All cards accounted for */
  for (int i = 0; i < 52; i++)
    {
      ASSERT_TRUE (found[i]) << "Missing card ID: " << i;
    }
}

TEST (ShuffleTest, NaivePreservesAllCards)
{
  card_t deck[52];
  int index = 0;

  for (int color = CLUB; color <= SPADE; color++)
    {
      for (int value = TWO; value <= ACE; value++)
        {
          deck[index++] = card_create ((color_t)color, (value_t)value);
        }
    }

  naive_shuffle (deck, 42);

  bool found[52] = { false };
  for (int i = 0; i < 52; i++)
    {
      int id = deck[i].id;
      ASSERT_GE (id, 0);
      ASSERT_LT (id, 52);
      found[id] = true;
    }

  for (int i = 0; i < 52; i++)
    {
      ASSERT_TRUE (found[i]);
    }
}

TEST (ShuffleTest, DeterministicWithSameSeed)
{
  card_t deck1[52], deck2[52];
  int index = 0;

  /* Create two identical decks */
  for (int color = CLUB; color <= SPADE; color++)
    {
      for (int value = TWO; value <= ACE; value++)
        {
          deck1[index] = card_create ((color_t)color, (value_t)value);
          deck2[index] = card_create ((color_t)color, (value_t)value);
          index++;
        }
    }

  /* Shuffle both with same seed */
  fisher_yates_shuffle (deck1, 12345);
  fisher_yates_shuffle (deck2, 12345);

  /* Should be identical */
  for (int i = 0; i < 52; i++)
    {
      ASSERT_EQ (deck1[i].id, deck2[i].id) << "Mismatch at position " << i;
    }
}

// ============================================================================
// Statistical uniformity test (Chi-squared)
// ============================================================================

TEST (ShuffleTest, FisherYatesUniformDistribution)
{
  const int num_shuffles = 10000;
  const int num_positions = 5; /* Test first 5 positions for speed */

  /* Count frequency of each card at each position */
  std::map<int, int> position_counts[num_positions];

  for (int trial = 0; trial < num_shuffles; trial++)
    {
      card_t deck[52];
      int index = 0;

      for (int color = CLUB; color <= SPADE; color++)
        {
          for (int value = TWO; value <= ACE; value++)
            {
              deck[index++] = card_create ((color_t)color, (value_t)value);
            }
        }

      fisher_yates_shuffle (deck, trial); /* Different seed each time */

      /* Record card IDs at tested positions */
      for (int pos = 0; pos < num_positions; pos++)
        {
          position_counts[pos][deck[pos].id]++;
        }
    }

  /* Chi-squared test for each position */
  double expected = num_shuffles / 52.0; /* Expected frequency per card */

  for (int pos = 0; pos < num_positions; pos++)
    {
      double chi_squared = 0.0;

      for (int card_id = 0; card_id < 52; card_id++)
        {
          int observed = position_counts[pos][card_id];
          double diff = observed - expected;
          chi_squared += (diff * diff) / expected;
        }

      /* For 51 degrees of freedom (52 cards - 1), critical value at p=0.05 is
       * ~68.7 */
      /* We use a more lenient threshold since we're only doing 10k trials */
      EXPECT_LT (chi_squared, 80.0)
          << "Position " << pos
          << " has non-uniform distribution (χ²=" << chi_squared << ")";
    }
}

// ============================================================================
// Shuffle actually changes order
// ============================================================================

TEST (ShuffleTest, FisherYatesChangesOrder)
{
  /* With 52! permutations the probability of the deck being identical after
   * shuffling with a fixed non-trivial seed is astronomically small. */
  card_t deck[52];
  int original_ids[52];
  int index = 0;

  for (int color = CLUB; color <= SPADE; color++)
    for (int value = TWO; value <= ACE; value++)
      {
        deck[index] = card_create ((color_t)color, (value_t)value);
        original_ids[index] = deck[index].id;
        index++;
      }

  fisher_yates_shuffle (deck, 99999);

  int differences = 0;
  for (int i = 0; i < 52; i++)
    if (deck[i].id != original_ids[i])
      differences++;

  EXPECT_GT (differences, 0) << "Shuffle did not change any card position";
}

TEST (ShuffleTest, NaiveShuffleChangesOrder)
{
  card_t deck[52];
  int original_ids[52];
  int index = 0;

  for (int color = CLUB; color <= SPADE; color++)
    for (int value = TWO; value <= ACE; value++)
      {
        deck[index] = card_create ((color_t)color, (value_t)value);
        original_ids[index] = deck[index].id;
        index++;
      }

  naive_shuffle (deck, 99999);

  int differences = 0;
  for (int i = 0; i < 52; i++)
    if (deck[i].id != original_ids[i])
      differences++;

  EXPECT_GT (differences, 0) << "Naive shuffle did not change any card position";
}

TEST (ShuffleTest, DifferentSeedsDifferentResults)
{
  /* Two different seeds should (with overwhelming probability) produce
   * different orderings. */
  card_t deck1[52], deck2[52];
  int index = 0;

  for (int color = CLUB; color <= SPADE; color++)
    for (int value = TWO; value <= ACE; value++)
      {
        deck1[index] = card_create ((color_t)color, (value_t)value);
        deck2[index] = deck1[index];
        index++;
      }

  fisher_yates_shuffle (deck1, 1);
  fisher_yates_shuffle (deck2, 2);

  int differences = 0;
  for (int i = 0; i < 52; i++)
    if (deck1[i].id != deck2[i].id)
      differences++;

  EXPECT_GT (differences, 0)
      << "Seeds 1 and 2 produced identical orderings";
}

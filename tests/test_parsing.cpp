#include <gtest/gtest.h>

extern "C"
{
#include "core/game.h"
#include "ui/utils/utils.h"
#include "ui/cli/command.h"
}

// ============================================================================
// parse_bid Test
// ============================================================================

TEST (ParseBid, ValidBids)
{
  int level;
  color_t suit;

  // Test d'une enchère classique
  EXPECT_EQ (parse_bid ((char *)"1H", &level, &suit), 1);
  EXPECT_EQ (level, 1);
  EXPECT_EQ (suit, HEART);

  // Test des limites (Niveau max et Sans Atout)
  EXPECT_EQ (parse_bid ((char *)"7NT", &level, &suit), 1);
  EXPECT_EQ (level, 7);
  EXPECT_EQ (suit, NO_TRUMP);

  // Test d'une autre couleur
  EXPECT_EQ (parse_bid ((char *)"4C", &level, &suit), 1);
  EXPECT_EQ (level, 4);
  EXPECT_EQ (suit, CLUB);
}

TEST (ParseBid, InvalidBids)
{
  int level;
  color_t suit;

  // Niveau hors limites
  EXPECT_EQ (parse_bid ((char *)"8H", &level, &suit), 0);
  EXPECT_EQ (parse_bid ((char *)"0S", &level, &suit), 0);

  // Couleur inexistante
  EXPECT_EQ (parse_bid ((char *)"1Z", &level, &suit), 0);

  // Format inversé ou incomplet
  EXPECT_EQ (parse_bid ((char *)"H1", &level, &suit), 0);
  EXPECT_EQ (parse_bid ((char *)"1", &level, &suit), 0);
  EXPECT_EQ (parse_bid ((char *)"", &level, &suit), 0);
}

// ============================================================================
// parse_card Tests
// ============================================================================

TEST (ParseCard, ValidCards)
{
  card_t card;

  // Test d'une carte normale
  EXPECT_EQ (parse_card ((char *)"2S", &card), 1);
  EXPECT_EQ (card.value, 2); // 2
  EXPECT_EQ (card.color, SPADE);

  // Test d'une carte à deux chiffres (10)
  EXPECT_EQ (parse_card ((char *)"10D", &card), 1);
  EXPECT_EQ (card.value, 10);
  EXPECT_EQ (card.color, DIAMOND);

  // Test des têtes (As, Roi, etc.)
  EXPECT_EQ (parse_card ((char *)"AH", &card), 1);
  EXPECT_EQ (card.value, ACE);
  EXPECT_EQ (card.color, HEART);

  EXPECT_EQ (parse_card ((char *)"QC", &card), 1);
  EXPECT_EQ (card.value, QUEEN);
  EXPECT_EQ (card.color, CLUB);
}

TEST (ParseCard, InvalidCards)
{
  card_t card;

  // Carte qui n'existe pas
  EXPECT_EQ (parse_card ((char *)"1H", &card), 0);
  EXPECT_EQ (parse_card ((char *)"11S", &card), 0);

  // Couleur invalide
  EXPECT_EQ (parse_card ((char *)"10X", &card), 0);

  // Inversions ou chaînes trop courtes/longues
  EXPECT_EQ (parse_card ((char *)"H10", &card), 0);
  EXPECT_EQ (parse_card ((char *)"A", &card), 0);
  EXPECT_EQ (parse_card ((char *)"100H", &card), 0);
}

// ============================================================================
// Tokenize Tests
// ============================================================================

TEST (UtilsTest, TokenizeCheck)
{
  char input[] = "  show   hand  "; // Multiples espaces et espaces en début/fin
  char *argv[MAX_ARGS];

  int argc = tokenize (input, argv);

  ASSERT_EQ (argc, 2);
  EXPECT_STREQ (argv[0], "show");
  EXPECT_STREQ (argv[1], "hand");
  EXPECT_EQ (argv[2], nullptr); // Vérifie la sentinelle NULL
}
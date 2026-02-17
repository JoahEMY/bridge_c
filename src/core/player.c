/**
 * @file player.c
 * @brief Implementation of player hand management functions
 */

#include "core/player.h"
#include "core/card.h"

void
player_add_card (player_t *player, card_t card)
{
  hand_add_card (&player->hand, card);
}

void
player_remove_card (player_t *player, card_t card)
{
  hand_remove_card (&player->hand, card);
}

bool
player_has_card (const player_t *player, card_t card)
{
  return hand_has_card (&player->hand, card);
}

bool
player_has_color (const player_t *player, color_t color)
{
  return hand_has_color (&player->hand, color);
}

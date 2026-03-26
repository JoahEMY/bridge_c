#ifndef GAME_AREA_H
#define GAME_AREA_H

#include "ui/utils/utils.h"

typedef struct card_data
{
  game_t *game;
  card_t card_played;
  GtkWidget *grid;
} card_data_t;

void clear_container (GtkWidget *container);
void update_game_display (GtkWidget *grid, game_t *game);

void set_north_hand (GtkWidget *grid, game_t *game);
void set_east_hand (GtkWidget *grid, game_t *game);
void set_west_hand (GtkWidget *grid, game_t *game);
void set_south_hand (GtkWidget *grid, game_t *game);

// generate the whole game area, with hands, fold and all
void set_game_area (GtkWidget *layout, game_t *game);
void set_fold_area (GtkWidget *grid, game_t *game);

void on_card_pressed (GtkGestureClick *gesture, int n_press, double x,
                      double y, gpointer card_data);

#endif // GAME_AREA_H

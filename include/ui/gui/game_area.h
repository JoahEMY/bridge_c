#ifndef GAME_AREA_H
#define GAME_AREA_H

#include "utils/utils.h"

#define CARD_HEIGHT 180
#define CARD_WIDTH 120
#define CARD_OVERLAP (CARD_WIDTH / 4)

void clear_container (GtkWidget *container);
void update_game_display (GtkWidget *grid, game_t *game,
                          config_info_t *config);

void add_hand_to_grid (GtkWidget *grid, game_t *game, direction_t abs_pos,
                       direction_t display_pos, int col, int row,
                       config_info_t *config);

// generate the whole game area, with hands, fold and all
void set_game_area (GtkWidget *layout, game_t *game, config_info_t *config);
void set_fold_area (GtkWidget *grid, game_t *game, config_info_t *config);

void on_card_pressed (GtkGestureClick *gesture, int n_press, double x,
                      double y, gpointer card_data);

#endif // GAME_AREA_H

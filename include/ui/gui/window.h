#ifndef WINDOW_H
#define WINDOW_H

#include "core/game.h"
#include "core/save.h"
#include "game_area.h"

typedef struct
{
  game_t *game;
  config_info_t *config;
  GtkApplication *app;
} activate_data_t;

int launch_window (config_info_t *config, game_t *game);
void apply_global_table_style ();
void set_game_grid (GtkWindow *window, game_t *game, config_info_t *config);
void activate (GtkApplication *game_app, gpointer activate_data);
#endif // WINDOW_H
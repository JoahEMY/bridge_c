#ifndef GUI_COMMAND_H
#define GUI_COMMAND_H

#include "utils/utils.h"

void game_reset (game_t *game, config_info_t *config);
void setup_window_actions (GtkApplicationWindow *window, game_t *game,
                           config_info_t *config);

#endif // COMMAND_H
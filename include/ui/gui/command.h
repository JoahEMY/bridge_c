#ifndef GUI_COMMAND_H
#define GUI_COMMAND_H

#include "ui/utils/utils.h"

void game_reset (game_t *game, config_info_t *config);
void set_shortcuts (GtkWidget *window, game_t *game, config_info_t *config);

#endif // COMMAND_H
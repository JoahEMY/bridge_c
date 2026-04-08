#ifndef INFO_AREA_H
#define INFO_AREA_H

#include "ui/utils/utils.h"

GtkWidget *set_bidding_history_columns (game_t *game, direction_t dir,
                                        config_info_t *config);
void set_info_panel (GtkWidget *layout, game_t *game, config_info_t *config);

#endif // INFO_AREA_H
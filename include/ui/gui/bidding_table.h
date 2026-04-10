#ifndef BIDDING_TABLE_H
#define BIDDING_TABLE_H

#include "core/bidding.h"
#include "utils/utils.h"

void update_bidding_table (GtkWidget *box, game_t *game,
                           config_info_t *config);

void create_special_bids_row (game_t *game, GtkWidget *box,
                              config_info_t *config);
void set_bidding_box (game_t *game, GtkWidget *bidding_table,
                      config_info_t *config);
void set_bidding_table (GtkWidget *overlay, game_t *game,
                        config_info_t *config);

#endif // BIDDING_TABLE_H
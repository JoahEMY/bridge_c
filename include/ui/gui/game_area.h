#ifndef GAME_AREA_H
#define GAME_AREA_H

#include "ui/utils/utils.h"

void set_north_hand (GtkWidget *grid);
void set_east_hand (GtkWidget *grid);
void set_west_hand (GtkWidget *grid);
void set_south_hand (GtkWidget *grid);

// generate the whole game area, with hands, fold and all
void set_game_area (GtkWidget *layout);

#endif // GAME_AREA_H

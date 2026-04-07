#ifndef NETWORK_GUI_H
#define NETWORK_GUI_H

#include "window.h"

gboolean on_network_message (GIOChannel *source, GIOCondition condition,
                             gpointer user_data);

#endif // NETWORK_GUI_H
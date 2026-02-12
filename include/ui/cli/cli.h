/**
 * @file cli.h
 * @brief Core shell logic for Bridge.
 * @details This is where the basic functions for the cli are
 */

#ifndef CLI_H
#define CLI_H

#include "core/config.h"

/* Lance l'interface en ligne de commande */
  int launch_cli (config_info_t config);

#endif // CLI_H
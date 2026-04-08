#ifndef NETWORK_EVENT_H
#define NETWORK_EVENT_H

#include "ui/utils/utils.h"

typedef struct
{
  void (*on_connected) (int fd);
  void (*on_hand_received) (hand_t hand);
  void (*on_bid_received) (direction_t player, bid_t bid);
  void (*on_card_played) (direction_t player, card_t card);
  void (*on_message) (const char *msg); // Pour les messages système/chat
} net_events_t;

#endif // NETWORK_EVENT_H
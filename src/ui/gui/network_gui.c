#include "ui/gui/network_gui.h"

gboolean
on_network_message (GIOChannel *source, GIOCondition condition,
                    gpointer user_data)
{
  activate_data_t *data = (activate_data_t *)user_data;

  // If the server crashed or closed the connection
  if (condition & (G_IO_HUP | G_IO_ERR))
    {
      printf ("[NETWORK] Le serveur a fermé la connexion.\n");
      return G_SOURCE_REMOVE; // Stop listening
    }

  char buffer[1024];
  gsize bytes_read;
  GError *error = NULL;

  // Read the message
  GIOStatus status = g_io_channel_read_chars (
      source, buffer, sizeof (buffer) - 1, &bytes_read, &error);

  if (status == G_IO_STATUS_NORMAL)
    {
      buffer[bytes_read] = '\0'; // Null-terminate the string
      printf ("[NETWORK REÇU] : %s\n", buffer);

      // --- LE PARSEUR ---
      char command[32];
      sscanf (buffer, "%s", command);

      if (strcmp (command, "PLAY") == 0)
        {
          int val, color;
          sscanf (buffer, "PLAY %d %d", &val, &color);
          card_t card = { .value = val, .color = color };

          // Update the local game state (no need to validate legality,
          // the server already checked!) Note: the playing direction should
          // also be retrieved from the buffer
          game_play_card (data->game, data->game->current_player, card);

          // TRIGGER THE DISPLAY!
          g_signal_emit_by_name (data->app, SIGNAL_CARD_PLAYED);
        }
      else if (strcmp (command, "BID") == 0)
        {
          // Same logic for bids
          // ...
          g_signal_emit_by_name (data->app, "bid-made");
        }
    }
  else if (status == G_IO_STATUS_EOF)
    {
      printf ("[NETWORK] Déconnecté par le serveur.\n");
      return G_SOURCE_REMOVE;
    }

  // Return CONTINUE so GTK keeps listening on this channel
  return G_SOURCE_CONTINUE;
}
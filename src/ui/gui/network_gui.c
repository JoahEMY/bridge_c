#include "ui/gui/network_gui.h"

gboolean
on_network_message (GIOChannel *source, GIOCondition condition,
                    gpointer user_data)
{
  activate_data_t *data = (activate_data_t *)user_data;

  // Si le serveur a planté ou coupé la connexion
  if (condition & (G_IO_HUP | G_IO_ERR))
    {
      printf ("[NETWORK] Le serveur a fermé la connexion.\n");
      return G_SOURCE_REMOVE; // Arrête d'écouter
    }

  char buffer[1024];
  gsize bytes_read;
  GError *error = NULL;

  // On lit le message
  GIOStatus status = g_io_channel_read_chars (
      source, buffer, sizeof (buffer) - 1, &bytes_read, &error);

  if (status == G_IO_STATUS_NORMAL)
    {
      buffer[bytes_read] = '\0'; // On termine bien la chaîne
      printf ("[NETWORK REÇU] : %s\n", buffer);

      // --- LE PARSEUR ---
      char command[32];
      sscanf (buffer, "%s", command);

      if (strcmp (command, "PLAY") == 0)
        {
          int val, color;
          sscanf (buffer, "PLAY %d %d", &val, &color);
          card_t card = { .value = val, .color = color };

          // On met à jour le jeu local (sans se soucier de vérifier si c'est
          // légal, le serveur a déjà vérifié !) Note: il faudra récupérer la
          // direction du joueur qui a joué depuis le buffer aussi
          game_play_card (data->game, data->game->current_player, card);

          // ON DÉCLENCHE L'AFFICHAGE !
          g_signal_emit_by_name (data->app, SIGNAL_CARD_PLAYED);
        }
      else if (strcmp (command, "BID") == 0)
        {
          // Même logique pour les enchères
          // ...
          g_signal_emit_by_name (data->app, "bid-made");
        }
    }
  else if (status == G_IO_STATUS_EOF)
    {
      printf ("[NETWORK] Déconnecté par le serveur.\n");
      return G_SOURCE_REMOVE;
    }

  // On retourne CONTINUE pour que GTK continue d'écouter ce canal
  return G_SOURCE_CONTINUE;
}
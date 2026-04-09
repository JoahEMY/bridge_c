#include "ui/gui/info_area.h"

typedef struct history_data
{
  game_t *game;
  GtkWidget *box;
  config_info_t *config;
} history_data_t;

void
update_bidding_history (gpointer history_data)
{
  history_data_t *data = (history_data_t *)history_data;
  if (data->config->verbose)
    {
      printf ("[INFO] Bidding history update triggered by signal '%s'.\n",
              SIGNAL_BID_MADE);
    }
  if (data->config->verbose)
    {
      printf ("[DEBUG] Dealer: %s | Nb of bid to check: %d\n",
              direction_to_string (data->game->dealer), data->game->bid_count);
    }
  clear_container (data->box);
  direction_t order[4];
  order[0] = data->game->dealer;
  for (int i = 1; i <= 3; i++)
    {
      order[i] = (data->game->dealer) + i;
      if (order[0] + i > 3)
        {
          order[i] -= 4;
        }
    }
  for (int i = 0; i < 4; i++)
    {
      GtkWidget *column
          = set_bidding_history_columns (data->game, order[i], data->config);
      gtk_box_append (GTK_BOX (data->box), column);
    }
}

GtkWidget *
create_bid_history_item (bid_t bid, config_info_t *config)
{
  // On entoure le label d'une box pour faire la bordure/fond
  GtkWidget *card = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  char *str_label;
  switch (bid.type)
    {
    case BID_CALL:
      str_label
          = g_strdup_printf ("%d%s", bid.level, color_to_string (bid.strain));

      if (bid.strain == NO_TRUMP)
        gtk_widget_add_css_class (card, "history-nt");
      else
        gtk_widget_add_css_class (card, "history-suit");
      break;

    case BID_PASS:
      gtk_widget_add_css_class (card, "history-pass");
      str_label = g_strdup ("PASS");
      break;

    case BID_DOUBLE:
      gtk_widget_add_css_class (card, "history-double");
      str_label = g_strdup ("X");
      break;

    case BID_REDOUBLE:
      gtk_widget_add_css_class (card, "history-redouble");
      str_label = g_strdup ("XX");
      break;

    default:
      str_label = g_strdup ("?");
      break;
    }

  if (config->settings.debug)
    {
      printf ("DEBUG] Created history item: %s\n", str_label);
    }

  GtkWidget *label = gtk_label_new (str_label);
  if (bid.strain == DIAMOND || bid.strain == HEART)
    {
      gtk_widget_add_css_class (label, "red-suits");
    }
  g_free (str_label);

  gtk_box_append (GTK_BOX (card), label);

  // Classes CSS selon le type d'enchère
  gtk_widget_add_css_class (card, "history-bid-card");

  return card;
}

GtkWidget *
set_bidding_history_columns (game_t *game, direction_t dir,
                             config_info_t *config)
{
  // 1. Créer la colonne verticale pour cette direction
  GtkWidget *col_vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);
  gtk_widget_add_css_class (col_vbox, "history-column");

  // 2. Ajouter l'en-tête (N, S, E ou W)
  GtkWidget *header = gtk_label_new (direction_to_string (dir));
  gtk_widget_add_css_class (header, "history-header");
  gtk_box_append (GTK_BOX (col_vbox), header);

  // 3. Parcourir l'historique des enchères
  // On ne traite que les enchères qui appartiennent à 'dir'
  for (int i = 0; i < game->bid_count; i++)
    {
      // On calcule à qui appartient l'enchère i
      // (dealer_dir + i) % 4 donne la direction du joueur actuel
      if ((game->dealer + i) % 4 == dir)
        {
          bid_t current_bid = game->bids[i];
          GtkWidget *bid_widget
              = create_bid_history_item (current_bid, config);
          gtk_box_append (GTK_BOX (col_vbox), bid_widget);
          if (config->settings.debug)
            {
              printf ("[DEBUG] Bid index %d assigned to column %s\n", i,
                      direction_to_string (dir));
            }
        }
    }

  return col_vbox;
}

void
create_bidding_history_area (GtkWidget *box, game_t *game,
                             config_info_t *config)
{
  // Un conteneur horizontal pour les 4 colonnes
  GtkWidget *history_hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_widget_add_css_class (history_hbox, "bidding-history-container");
  history_data_t *history_data = g_new0 (history_data_t, 1);
  history_data->box = history_hbox;
  history_data->game = game;
  history_data->config = config;

  // On attache la structure au widget.
  // g_free sera appelé automatiquement quand history_hbox sera détruit.
  g_object_set_data_full (G_OBJECT (history_hbox), "my-history-ptr",
                          history_data, g_free);

  gulong handler_id = g_signal_connect_swapped (
      g_application_get_default (), SIGNAL_BID_MADE,
      G_CALLBACK (update_bidding_history), history_data);

  // OPTIONNEL : Si tu veux aussi déconnecter le signal proprement à la
  // destruction
  g_object_set_data (G_OBJECT (history_hbox), "signal-handler",
                     GUINT_TO_POINTER (handler_id));

  update_bidding_history (history_data);

  gtk_box_append (GTK_BOX (box), history_hbox);
}

void
set_info_panel (GtkWidget *layout, game_t *game, config_info_t *config)
{
  (void)game;
  GtkWidget *sidebar = gtk_box_new (GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_size_request (sidebar, 500, -1); // Largeur fixe de 300px
  gtk_widget_add_css_class (sidebar, "sidebar-style");
  gtk_box_append (GTK_BOX (layout), sidebar);

  // Exemple : Ajouter un titre dans la sidebar
  GtkWidget *label = gtk_label_new ("Enchères / Scores");
  gtk_widget_set_margin_top (label, 20);
  gtk_box_append (GTK_BOX (sidebar), label);

  create_bidding_history_area (sidebar, game, config);
}
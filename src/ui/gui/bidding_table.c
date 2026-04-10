#include "ui/gui/bidding_table.h"

typedef struct bid_data
{
  bid_t bid;
  game_t *game;
  GtkWidget *box;
  config_info_t *config;
} bid_data_t;

void
update_bidding_table (GtkWidget *box, game_t *game, config_info_t *config)
{
  // Le 'box' passé ici est le 'normal_bid_box'.
  // Le conteneur complet (avec le label "Bidding Table") est son parent.
  GtkWidget *bidding_table_root = gtk_widget_get_parent (box);

  if (game->phase == PHASE_BIDDING)
    {
      // 1. On s'assure que la table est visible
      gtk_widget_set_visible (bidding_table_root, TRUE);

      // 2. On rafraîchit le contenu
      clear_container (box);
      set_bidding_box (game, box, config);
      create_special_bids_row (game, box, config);

      if (config && config->settings.debug)
        g_print ("[DEBUG] Bidding table updated and visible.\n");
    }
  else
    {
      // 3. On cache simplement la table au lieu de la détruire
      gtk_widget_set_visible (bidding_table_root, FALSE);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      if (config && config->verbose)
        g_print ("[INFO] Bidding phase done, hiding bidding table.\n");
    }
}

void
on_bid_made_signal (gpointer user_data)
{
  bid_data_t *data = (bid_data_t *)user_data;

  if (data->config && data->config->verbose)
    g_print (
        "[INFO] Signal 'bid-made' reçu. Refresh de la table d'enchères.\n");

  // On appelle ta fonction existante
  update_bidding_table (data->box, data->game, data->config);
}

void
on_bid_pressed (GtkGestureClick *gesture, int n_press, double x, double y,
                gpointer bid_data)
{
  (void)gesture;
  (void)n_press;
  (void)x;
  (void)y;

  bid_data_t *data = (bid_data_t *)bid_data;
  if (data->config->verbose)
    {
      g_print ("[INFO] Trying to bid : %d %s by %s\n", data->bid.level,
               get_suit_full_name (data->bid.strain),
               direction_to_string (data->bid.bidder));
    }

  if (game_add_bid (data->game, data->bid))
    {
      if (data->config->settings.debug)
        g_print ("[DEBUG] Bid accepted by game engine.\n");
      update_bidding_table (data->box, data->game, data->config);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
    }
  else
    {
      fprintf (stderr, "[ERROR] : failed to make bid\n");
    }
}

static GtkWidget *
create_bidding_row (game_t *game, int row, GtkWidget *box,
                    config_info_t *config)
{
  const char *columns[] = { S_CLUB, S_DIAMOND, S_HEART, S_SPADE, "NT" };
  GtkWidget *row_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_widget_add_css_class (row_box, "bidding-row");

  char label_str[3];
  sprintf (label_str, "%d", row);
  GtkWidget *bid_label = gtk_label_new (label_str);
  gtk_widget_add_css_class (bid_label, "bidding-text");
  gtk_box_append (GTK_BOX (row_box), bid_label);

  for (int col = 0; col < 5; col++)
    {
      GtkWidget *btn = gtk_button_new_with_label (columns[col]);
      if (col == 1 || col == 2)
        {
          gtk_widget_add_css_class (btn, "red-suits");
        }
      gtk_box_append (GTK_BOX (row_box), btn);

      bid_data_t *bid_data = g_new0 (bid_data_t, 1);
      bid_t bid = { game->current_player, BID_CALL, row, (color_t)col };
      bid_data->game = game;
      bid_data->bid = bid;
      bid_data->box = box;
      bid_data->config = config;
      if (!bidding_is_valid (game->bids, game->bid_count, bid))
        {
          if (config && config->settings.debug)
            {
              g_print ("[DEBUG] Bid %d%s is invalid.\n", row, columns[col]);
            }
          gtk_widget_add_css_class (btn, "bid-button");
          gtk_widget_add_css_class (btn, "invalid-bid-button");
          gtk_widget_set_sensitive (btn, FALSE);
        }
      else
        {
          gtk_widget_add_css_class (btn, "bid-button");
          gtk_widget_add_css_class (btn, "valid-bid-button");

          GtkGesture *gesture = gtk_gesture_click_new ();
          g_signal_connect (gesture, "pressed", G_CALLBACK (on_bid_pressed),
                            bid_data);
          g_object_set_data_full (G_OBJECT (gesture), "bid-data", bid_data,
                                  g_free);
          gtk_widget_add_controller (btn, GTK_EVENT_CONTROLLER (gesture));
        }
    }
  return row_box;
}

void
create_special_bids_row (game_t *game, GtkWidget *box, config_info_t *config)
{
  // Une boîte horizontale avec un bel espacement
  GtkWidget *row_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 15);
  gtk_widget_set_halign (row_box, GTK_ALIGN_CENTER);
  gtk_widget_add_css_class (row_box, "special-bids-row");
  gtk_widget_set_margin_top (row_box, 10);

  // Liste des boutons spéciaux
  const char *labels[] = { "PASS", "DOUBLE", "REDOUBLE" };
  bid_type_t types[] = { BID_PASS, BID_DOUBLE, BID_REDOUBLE };
  const char *classes[]
      = { "pass-button", "double-button", "redouble-button" };

  for (int i = 0; i < 3; i++)
    {
      GtkWidget *btn = gtk_button_new_with_label (labels[i]);
      gtk_widget_add_css_class (btn, "bid-button"); // Base glossy
      gtk_box_append (GTK_BOX (row_box), btn);

      // Ici, il faudra ajouter une logique pour désactiver Double/Redouble
      // si les conditions de jeu ne sont pas remplies.

      bid_data_t *bid_data = g_new0 (bid_data_t, 1);
      bid_data->game = game;
      bid_data->box = box;
      bid_t bid = { game->current_player, types[i], 0, 0 };
      bid_data->bid = bid;
      bid_data->config = config;
      // level et suit ne servent pas pour un PASS
      if (!bidding_is_valid (game->bids, game->bid_count, bid))
        {
          if (config && config->settings.debug)
            {
              g_print ("[DEBUG] Bid %s is invalid.\n", labels[i]);
            }
          gtk_widget_add_css_class (btn, "invalid-bid-button");
        }
      else
        {
          gtk_widget_add_css_class (btn, "valid-bid-button");
          gtk_widget_add_css_class (btn, classes[i]); // Couleur spécifique
        }

      GtkGesture *gesture = gtk_gesture_click_new ();
      g_signal_connect (gesture, "pressed", G_CALLBACK (on_bid_pressed),
                        bid_data);
      g_object_set_data_full (G_OBJECT (gesture), "bid-data", bid_data,
                              g_free);
      gtk_widget_add_controller (btn, GTK_EVENT_CONTROLLER (gesture));
    }

  gtk_box_append (GTK_BOX (box), row_box);
}

void
set_bidding_box (game_t *game, GtkWidget *box, config_info_t *config)
{
  contract_t current = bidding_get_contract (game->bids, game->bid_count);
  if (config && config->verbose)
    printf ("[INFO] current contract : %d %s\n", current.level,
            get_suit_full_name (current.strain));

  for (int row = 1; row <= 7; row++)
    {
      GtkWidget *row_widget = create_bidding_row (game, row, box, config);
      gtk_box_append (GTK_BOX (box), row_widget);
    }
}

GtkWidget *
create_bidding_table (game_t *game, config_info_t *config)
{
  GtkWidget *bidding_table = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (bidding_table, "bidding-table");

  GtkWidget *label = gtk_label_new ("Bidding Table");
  gtk_widget_add_css_class (label, "bidding-text");
  gtk_box_append (GTK_BOX (bidding_table), label);

  GtkWidget *normal_bid_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_append (GTK_BOX (bidding_table), normal_bid_box);

  // Préparation pour le signal
  bid_data_t *signal_data = g_new0 (bid_data_t, 1);
  signal_data->game = game;
  signal_data->config = config;
  signal_data->box = normal_bid_box;

  // On attache les données au widget pour qu'elles soient libérées avec lui
  g_object_set_data_full (G_OBJECT (normal_bid_box), "signal-bid-data",
                          signal_data, g_free);

  // On connecte le signal global de l'application
  g_signal_connect_swapped (g_application_get_default (), "bid-made",
                            G_CALLBACK (on_bid_made_signal), signal_data);

  update_bidding_table (normal_bid_box, game, config);

  return bidding_table;
}

void
set_bidding_table (GtkWidget *overlay, game_t *game, config_info_t *config)
{
  (void)config;

  if (config && config->verbose)
    g_print ("[INFO] Bidding interface initialization.\n");

  GtkWidget *bidding_table = create_bidding_table (game, config);

  gtk_overlay_add_overlay (GTK_OVERLAY (overlay), bidding_table);

  gtk_widget_set_halign (bidding_table, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (bidding_table, GTK_ALIGN_CENTER);
}
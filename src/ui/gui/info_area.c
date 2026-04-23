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
  // Wrap the label in a box to create the border/background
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

  // CSS classes based on the bid type
  gtk_widget_add_css_class (card, "history-bid-card");

  return card;
}

GtkWidget *
set_bidding_history_columns (game_t *game, direction_t dir,
                             config_info_t *config)
{
  // 1. Create the vertical column for this direction
  GtkWidget *col_vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);
  gtk_widget_add_css_class (col_vbox, "history-column");

  // 2. Add the header (N, S, E or W)
  GtkWidget *header = gtk_label_new (direction_to_string (dir));
  gtk_widget_add_css_class (header, "history-header");
  gtk_box_append (GTK_BOX (col_vbox), header);

  // 3. Iterate over the bidding history
  // Only process bids that belong to 'dir'
  for (int i = 0; i < game->bid_count; i++)
    {
      // Calculate which player owns bid i
      // (dealer_dir + i) % 4 gives the current player's direction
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
  // A horizontal container for the 4 columns
  GtkWidget *history_hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_widget_add_css_class (history_hbox, "bidding-history-container");
  history_data_t *history_data = g_new0 (history_data_t, 1);
  history_data->box = history_hbox;
  history_data->game = game;
  history_data->config = config;

  // Attach the struct to the widget.
  // g_free will be called automatically when history_hbox is destroyed.
  g_object_set_data_full (G_OBJECT (history_hbox), "my-history-ptr",
                          history_data, g_free);

  gulong handler_id = g_signal_connect_swapped (
      g_application_get_default (), SIGNAL_BID_MADE,
      G_CALLBACK (update_bidding_history), history_data);

  // OPTIONAL: To also properly disconnect the signal on destruction
  g_object_set_data (G_OBJECT (history_hbox), "signal-handler",
                     GUINT_TO_POINTER (handler_id));

  update_bidding_history (history_data);

  gtk_box_append (GTK_BOX (box), history_hbox);
}

/* ============================================================
 * Trick history
 * ============================================================ */

static GtkWidget *
create_trick_history_header (void)
{
  GtkWidget *row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_add_css_class (row, "trick-header-row");

  const char *cols[] = { "#", "N", "E", "S", "W", "Winner" };
  for (int c = 0; c < 6; c++)
    {
      GtkWidget *lbl = gtk_label_new (cols[c]);
      gtk_widget_add_css_class (lbl, "trick-header-cell");
      gtk_widget_set_hexpand (lbl, TRUE);
      gtk_box_append (GTK_BOX (row), lbl);
    }
  return row;
}

static GtkWidget *
create_trick_history_row (int index, const played_trick_t *trick,
                          config_info_t *config)
{
  (void)config;
  GtkWidget *row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_add_css_class (row, index % 2 == 0 ? "trick-row-even"
                                                : "trick-row-odd");

  /* Trick number */
  char buf[16];
  snprintf (buf, sizeof (buf), "%d", index + 1);
  GtkWidget *num = gtk_label_new (buf);
  gtk_widget_add_css_class (num, "trick-cell");
  gtk_widget_set_hexpand (num, TRUE);
  gtk_box_append (GTK_BOX (row), num);

  /* One card cell per direction N/E/S/W */
  for (int d = NORTH; d <= WEST; d++)
    {
      const card_t *c = &trick->cards[d];
      char card_str[16];
      snprintf (card_str, sizeof (card_str), "%s%s",
                value_to_string (c->value), color_to_string (c->color));
      GtkWidget *lbl = gtk_label_new (card_str);
      gtk_widget_add_css_class (lbl, "trick-cell");
      if (c->color == HEART || c->color == DIAMOND)
        gtk_widget_add_css_class (lbl, "trick-cell-red");
      if (d == (int)trick->winner)
        gtk_widget_add_css_class (lbl, "trick-cell-winner");
      gtk_widget_set_hexpand (lbl, TRUE);
      gtk_box_append (GTK_BOX (row), lbl);
    }

  /* Winner column */
  GtkWidget *winner = gtk_label_new (direction_to_string (trick->winner));
  gtk_widget_add_css_class (winner, "trick-cell");
  gtk_widget_add_css_class (winner, "trick-cell-winner");
  gtk_widget_set_hexpand (winner, TRUE);
  gtk_box_append (GTK_BOX (row), winner);

  return row;
}

static void
update_trick_history (gpointer user_data)
{
  history_data_t *data = (history_data_t *)user_data;
  clear_container (data->box);

  int count = 0;
  const played_trick_t *tricks = game_get_played_tricks (data->game, &count);

  for (int i = 0; i < count; i++)
    {
      GtkWidget *row = create_trick_history_row (i, &tricks[i], data->config);
      gtk_box_append (GTK_BOX (data->box), row);
    }
}

static void
create_trick_history_area (GtkWidget *box, game_t *game, config_info_t *config)
{
  GtkWidget *section = gtk_box_new (GTK_ORIENTATION_VERTICAL, 4);
  gtk_widget_add_css_class (section, "trick-history-section");
  gtk_box_append (GTK_BOX (box), section);

  GtkWidget *title = gtk_label_new ("Played Tricks");
  gtk_widget_add_css_class (title, "trick-history-title");
  gtk_widget_set_margin_top (title, 10);
  gtk_box_append (GTK_BOX (section), title);

  gtk_box_append (GTK_BOX (section), create_trick_history_header ());

  /* Scrollable area for the trick rows */
  GtkWidget *scroll = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroll),
                                  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_widget_set_vexpand (scroll, TRUE);
  gtk_box_append (GTK_BOX (section), scroll);

  GtkWidget *rows_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 2);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroll), rows_box);

  history_data_t *hdata = g_new0 (history_data_t, 1);
  hdata->game = game;
  hdata->box = rows_box;
  hdata->config = config;
  g_object_set_data_full (G_OBJECT (rows_box), "trick-history-data", hdata,
                          g_free);

  g_signal_connect_swapped (g_application_get_default (), SIGNAL_CARD_PLAYED,
                            G_CALLBACK (update_trick_history), hdata);

  update_trick_history (hdata);
}

/* ============================================================
 * Current Player Indicator
 * ============================================================ */

typedef struct
{
  game_t *game;
  GtkWidget *label;
} current_player_data_t;

static void
update_current_player_label (gpointer user_data)
{
  current_player_data_t *data = (current_player_data_t *)user_data;

  // Si la partie est terminée
  if (data->game->phase == PHASE_FINISHED)
    {
      gtk_label_set_markup (GTK_LABEL (data->label), "<b>Game Over</b>");
      return;
    }

  // Déterminer l'action en cours
  const char *action
      = (data->game->phase == PHASE_BIDDING) ? "to bid" : "to play";
  const char *player_str = direction_to_string (data->game->current_player);

  // Création d'un texte formaté (Markup Pango) pour mettre le joueur en gras
  char *markup = g_strdup_printf (
      "<span size='large'>Current Turn: <b>%s</b> <i>(%s)</i></span>",
      player_str, action);

  gtk_label_set_markup (GTK_LABEL (data->label), markup);
  g_free (markup);
}

static void
create_current_player_area (GtkWidget *box, game_t *game)
{
  // 1. Création du conteneur
  GtkWidget *section = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);
  gtk_widget_add_css_class (section, "current-player-section");

  // On ajoute un peu de marge en haut pour le séparer de l'historique des plis
  gtk_widget_set_margin_top (section, 20);
  gtk_widget_set_halign (section, GTK_ALIGN_CENTER);

  gtk_box_append (GTK_BOX (box), section);

  // 2. Création du label dynamique
  GtkWidget *label = gtk_label_new ("");
  gtk_widget_add_css_class (label, "current-player-label");
  gtk_box_append (GTK_BOX (section), label);

  // 3. Préparation des données pour les signaux
  current_player_data_t *cp_data = g_new0 (current_player_data_t, 1);
  cp_data->game = game;
  cp_data->label = label;

  // Libération automatique de la mémoire à la destruction du widget
  g_object_set_data_full (G_OBJECT (section), "current-player-data", cp_data,
                          g_free);

  // 4. Connexion aux signaux globaux
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_CARD_PLAYED,
                            G_CALLBACK (update_current_player_label), cp_data);

  // Note : Assure-toi que la macro SIGNAL_BID_MADE correspond bien à ton
  // signal "bid-made"
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_BID_MADE,
                            G_CALLBACK (update_current_player_label), cp_data);

  // 5. Mise à jour initiale pour afficher le premier joueur
  update_current_player_label (cp_data);
}

void
set_info_panel (GtkWidget *layout, game_t *game, config_info_t *config)
{
  GtkWidget *sidebar = gtk_box_new (GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_size_request (sidebar, 300, -1);
  gtk_widget_add_css_class (sidebar, "sidebar-style");
  gtk_box_append (GTK_BOX (layout), sidebar);

  GtkWidget *bids_label = gtk_label_new ("Bids");
  gtk_widget_add_css_class (bids_label, "sidebar-section-title");
  gtk_widget_set_margin_top (bids_label, 10);
  gtk_box_append (GTK_BOX (sidebar), bids_label);

  create_bidding_history_area (sidebar, game, config);
  create_trick_history_area (sidebar, game, config);
  create_current_player_area (sidebar, game);
}
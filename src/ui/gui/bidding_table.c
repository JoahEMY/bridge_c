#include "ui/gui/bidding_table.h"

typedef struct bid_data
{
  game_t *game;
  bid_type_t type;
  int level;
  color_t suit;
  GtkWidget *box;
} bid_data_t;

void
update_bidding_table (GtkWidget *box, game_t *game)
{
  clear_container (box);
  set_bidding_box (game, box);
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

  bid_t new_bid
      = { data->game->current_player, data->type, data->level, data->suit };
  g_print ("Clic detected ! Bid made : %d %s\n", data->level,
           get_suit_full_name (data->suit));

  if (game_add_bid (data->game, new_bid))
    {
      printf ("BID SUCCESSFULL\n");
      update_bidding_table (data->box, data->game);
    }
  else
    {
      fprintf (stderr, "ERROR : failed to make bid\n");
    }
}

static gboolean
is_bid_valid (int row, int col, int current_level, color_t current_suit)
{
  if (current_level == 0)
    return TRUE;

  int new_bid_index = (row - 1) * 5 + col;
  int current_bid_index = (current_level - 1) * 5 + (int)current_suit;

  return new_bid_index > current_bid_index;
}

static GtkWidget *
create_bidding_row (game_t *game, int row, int curr_lvl, color_t curr_suit,
                    GtkWidget *box)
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
      gtk_box_append (GTK_BOX (row_box), btn);

      if (!is_bid_valid (row, col, curr_lvl, curr_suit))
        {
          gtk_widget_add_css_class (btn, "bid-button");
          gtk_widget_add_css_class (btn, "invalid-bid-button");
          gtk_widget_set_sensitive (btn, FALSE);
        }
      else
        {
          gtk_widget_add_css_class (btn, "bid-button");
          gtk_widget_add_css_class (btn, "valid-bid-button");

          bid_data_t *bid_data = g_new0 (bid_data_t, 1);
          bid_data->game = game;
          bid_data->type = BID_CALL;
          bid_data->level = row;
          bid_data->suit = (color_t)col;
          bid_data->box = box;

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

static GtkWidget *
create_special_bids_row (game_t *game)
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
      gtk_widget_add_css_class (btn, classes[i]);   // Couleur spécifique

      // Ici, il faudra ajouter une logique pour désactiver Double/Redouble
      // si les conditions de jeu ne sont pas remplies.

      bid_data_t *bid_data = g_new0 (bid_data_t, 1);
      bid_data->game = game;
      bid_data->type = types[i];
      // level et suit ne servent pas pour un PASS

      GtkGesture *gesture = gtk_gesture_click_new ();
      g_signal_connect (gesture, "pressed", G_CALLBACK (on_bid_pressed),
                        bid_data);
      g_object_set_data_full (G_OBJECT (gesture), "bid-data", bid_data,
                              g_free);
      gtk_widget_add_controller (btn, GTK_EVENT_CONTROLLER (gesture));

      gtk_box_append (GTK_BOX (row_box), btn);
    }

  return row_box;
}

void
set_bidding_box (game_t *game, GtkWidget *box)
{
  contract_t current = bidding_get_contract (game->bids, game->bid_count);

  printf ("CURRENT CONTRACT = %d %s\n", current.level,
          get_suit_full_name (current.strain));

  for (int row = 1; row <= 7; row++)
    {
      GtkWidget *row_widget
          = create_bidding_row (game, row, current.level, current.strain, box);
      gtk_box_append (GTK_BOX (box), row_widget);
    }
}

GtkWidget *
create_bidding_table (game_t *game)
{
  GtkWidget *bidding_table = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (bidding_table, "bidding-table");

  GtkWidget *label = gtk_label_new ("Bidding Table");
  gtk_widget_add_css_class (label, "bidding-text");
  gtk_box_append (GTK_BOX (bidding_table), label);

  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_append (GTK_BOX (bidding_table), box);
  update_bidding_table (box, game);

  gtk_box_append (GTK_BOX (bidding_table), create_special_bids_row (game));
  return bidding_table;
}

void
set_bidding_table (GtkWidget *overlay, game_t *game, config_info_t *config)
{
  (void)config;

  printf ("CREATING BIDDING TABLE\n");

  GtkWidget *bidding_table = create_bidding_table (game);

  gtk_overlay_add_overlay (GTK_OVERLAY (overlay), bidding_table);

  gtk_widget_set_halign (bidding_table, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (bidding_table, GTK_ALIGN_CENTER);
}
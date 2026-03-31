#include "ui/gui/bidding_table.h"

typedef struct bid_data
{
  game_t *game;
  bid_type_t type;
  int level;
  color_t suit;
} bid_data_t;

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
    }
  else
    {
      fprintf (stderr, "ERROR : failed to make bid\n");
    }
}

GtkWidget *
create_bidding_box (game_t *game)
{
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  const char *columns[] = { S_CLUB, S_DIAMOND, S_HEART, S_SPADE, "NT" };

  contract_t current_contract
      = bidding_get_contract (game->bids, game->bid_count);
  int current_level = current_contract.level;
  color_t current_suit = current_contract.strain;
  current_level = 3;
  current_suit = HEART;
  printf ("CURRENT CONTRACT = %d %s\n", current_level,
          get_suit_full_name ((color_t)current_suit));

  for (int row = 1; row <= 7; row++)
    {
      GtkWidget *row_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
      gtk_widget_add_css_class (row_box, "bidding-row");

      char label_str[3];
      sprintf (label_str, "%d", row);
      GtkWidget *bid_value = gtk_label_new (label_str);
      gtk_widget_add_css_class (bid_value, "bidding-text");
      gtk_box_append (GTK_BOX (row_box), bid_value);

      for (int col = 0; col < 5; col++)
        {
          GtkWidget *btn = gtk_button_new_with_label (columns[col]);
          gtk_widget_add_css_class (btn, "bid-button");
          gtk_box_append (GTK_BOX (row_box), btn);

          if ((row - 1) * 5 + col
              <= (current_level - 1) * 5 + (int)current_suit)
            {
              gtk_widget_add_css_class (btn, "invalid-bid-button");
            }
          else
            {
              gtk_widget_add_css_class (btn, "valid-bid-button");
              GtkGesture *gesture = gtk_gesture_click_new ();
              gtk_widget_add_controller (btn, GTK_EVENT_CONTROLLER (gesture));
              bid_data_t *bid_data = g_new0 (bid_data_t, 1);
              bid_data->game = game;
              bid_data->type = BID_CALL;
              bid_data->level = row;
              bid_data->suit = (color_t)col;

              g_signal_connect (gesture, "pressed",
                                G_CALLBACK (on_bid_pressed), bid_data);
              g_object_set_data_full (G_OBJECT (gesture), "bid-data", bid_data,
                                      g_free);
            }
        }

      gtk_box_append (GTK_BOX (box), row_box);
    }
  return box;
}

GtkWidget *
create_bidding_table (game_t *game)
{
  GtkWidget *bidding_table = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (bidding_table, "bidding-table");

  GtkWidget *label = gtk_label_new ("Bidding Table");
  gtk_widget_add_css_class (label, "bidding-text");
  gtk_box_append (GTK_BOX (bidding_table), label);

  GtkWidget *bidding_box = create_bidding_box (game);
  gtk_box_append (GTK_BOX (bidding_table), bidding_box);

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
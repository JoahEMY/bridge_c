#include "ui/gui/game_area.h"
#include "network/client.h"
#include "ui/gui/bidding_table.h"

typedef struct card_data
{
  game_t *game;
  card_t card_played;
  GtkWidget *grid;
  config_info_t *config;
  int client_socket;
} card_data_t;

void
update_game_display (GtkWidget *grid, game_t *game, config_info_t *config)
{
  if (config && config->settings.debug)
    g_print ("[DEBUG] update_game_display: Clearing and redrawing grid.\n");

  clear_container (grid);
  set_fold_area (grid, game, config);
  add_hand_to_grid (grid, game, NORTH, 1, 0, config);
  add_hand_to_grid (grid, game, SOUTH, 1, 2, config);
  add_hand_to_grid (grid, game, EAST, 2, 1, config);
  add_hand_to_grid (grid, game, WEST, 0, 1, config);
}

void
on_card_played_signal (gpointer user_data)
{
  card_data_t *data = (card_data_t *)user_data;

  if (data->config && data->config->verbose)
    g_print (
        "[INFO] 'card-played' signal received. Refreshing the game board.\n");

  update_game_display (data->grid, data->game, data->config);
}

void
on_card_pressed (GtkGestureClick *gesture, int n_press, double x, double y,
                 gpointer card_data)
{
  (void)gesture;
  (void)n_press;
  (void)x;
  (void)y;
  card_data_t *data = (card_data_t *)card_data;

  if (data->config && data->config->verbose)
    {
      g_print ("[INFO] Attempting to play: %s of %s\n",
               value_to_string (data->card_played.value),
               get_suit_full_name (data->card_played.color));
    }
  if (data->config->server_fd < 0)
    {

      if (!game_play_card (data->game, data->game->current_player,
                           data->card_played))
        {
          fprintf (stderr, "[ERROR] : failed to play card\n");
        }
      else
        {
          if (data->config && data->config->settings.debug)
            g_print ("[DEBUG] Card played successfully. Emitting signal...\n");

          update_game_display (data->grid, data->game, data->config);
          g_signal_emit_by_name (g_application_get_default (),
                                 SIGNAL_CARD_PLAYED);
        }
    }
  else
    {
      if (!net_play_card (data->client_socket, data->card_played,
                          data->config))
        {
          fprintf (stderr, "[ERROR] : failed to play card\n");
        }
    }
}

void
make_card_playable (GtkWidget *card_img, card_data_t *card_data)
{
  gtk_widget_add_css_class (card_img, "card-anim");
  GtkGesture *gesture = gtk_gesture_click_new ();
  gtk_widget_add_controller (card_img, GTK_EVENT_CONTROLLER (gesture));

  g_signal_connect (gesture, "pressed", G_CALLBACK (on_card_pressed),
                    card_data);

  g_object_set_data_full (G_OBJECT (gesture), "card-data", card_data, g_free);
}

static GtkWidget *
create_hand_card_widget (card_t card, gboolean is_reversed,
                         direction_t direction, int w, int h,
                         card_data_t *card_data, config_info_t *config)
{
  GtkWidget *card_img;

  if (is_reversed)
    {
      card_img = create_card_from_png ("", "Back", config);
    }
  else
    {
      card_img = create_card_from_png (get_suit_full_name (card.color),
                                       value_to_string (card.value), config);
    }

  if (direction == WEST)
    {
      gtk_widget_add_css_class (card_img, "card-rotated-west");
    }
  else if (direction == EAST)
    {
      gtk_widget_add_css_class (card_img, "card-rotated-east");
    }
  else if (direction == SOUTH)
    {
      make_card_playable (card_img, card_data);
    }

  gtk_widget_set_size_request (card_img, w, h);
  return card_img;
}

void
add_hand_to_grid (GtkWidget *grid, game_t *game, direction_t pos, int col,
                  int row, config_info_t *config)
{

  // 1. Configuration based on position
  gboolean is_vertical = (pos == EAST || pos == WEST);
  gboolean is_reversed
      = (pos != SOUTH && !config->open_game && game->dummy != pos);
  bool can_play = (game->phase == PHASE_PLAY);

  GtkWidget *hand_fixed = gtk_fixed_new ();
  gtk_widget_add_css_class (hand_fixed, "highlight-widget");
  gtk_widget_add_css_class (hand_fixed, "hand");
  gtk_widget_set_sensitive (hand_fixed, can_play);

  // Base dimensions (adjust according to your PNG files)
  int y_offset = pos == SOUTH ? CARD_HEIGHT * 0.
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
    g_print ("[INFO] Signal 'card-played' reçu. Refresh du plateau de jeu.\n");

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
      g_print ("[INFO] Tentative de jeu : %s de %s\n",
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

  // 1. Configuration selon la position
  gboolean is_vertical = (pos == EAST || pos == WEST);
  gboolean is_reversed
      = (pos != SOUTH && !config->open_game && game->dummy != pos);
  bool can_play = (game->phase == PHASE_PLAY);

  GtkWidget *hand_fixed = gtk_fixed_new ();
  gtk_widget_add_css_class (hand_fixed, "highlight-widget");
  gtk_widget_add_css_class (hand_fixed, "hand");
  gtk_widget_set_sensitive (hand_fixed, can_play);

  // Dimensions de base (à ajuster selon tes fichiers PNG)
  int y_offset = pos == SOUTH ? CARD_HEIGHT * 0.15 : 0;
  int w_offset
      = pos == EAST || pos == WEST ? CARD_HEIGHT * 0.15 : CARD_WIDTH * 0.15;

  // Si c'est Est ou Ouest, on inverse Largeur et Hauteur à cause de la
  // rotation

  hand_t *hand = &game->player_list[pos].hand;
  card_t *card_list = get_card_list_from_hand (*hand, config);
  int count = hand_count (hand);

  if (config && config->settings.debug)
    g_print ("[DEBUG] Drawing hand for %s (%d cards)\n",
             direction_to_string (pos), count);

  for (int i = 0; i < count; i++)
    {
      card_data_t *card_data = g_new0 (card_data_t, 1);
      if (pos == SOUTH)
        {
          card_data->game = game;
          card_data->card_played = card_list[i];
          card_data->grid = grid;
          card_data->config = config;
        }
      GtkWidget *card_img = create_hand_card_widget (
          card_list[i], is_reversed, pos, CARD_WIDTH, CARD_HEIGHT, card_data,
          config);

      // Calcul de la position dans le GtkFixed
      int x = is_vertical ? 0 : i * CARD_OVERLAP;
      int y = is_vertical ? i * CARD_OVERLAP : 0;

      gtk_fixed_put (GTK_FIXED (hand_fixed), card_img, x + w_offset,
                     y + y_offset);
    }

  // On donne une taille globale au container pour que la Grid sache quoi faire
  int total_w = is_vertical ? CARD_WIDTH : (count * CARD_OVERLAP) + CARD_WIDTH;
  int total_h
      = is_vertical ? (count * CARD_OVERLAP) + CARD_HEIGHT : CARD_HEIGHT;
  gtk_widget_set_size_request (hand_fixed, total_w, total_h);
  if (config && config->verbose)
    printf ("[INFO] %s : TOTAL WIDTH = %d, TOTAL HEIGHT = %d\n",
            direction_to_string (pos), total_w, total_h);

  // Alignement automatique selon la place
  gtk_widget_set_halign (hand_fixed, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (hand_fixed, GTK_ALIGN_CENTER);

  gtk_grid_attach (GTK_GRID (grid), hand_fixed, col, row, 1, 1);
}

void
set_fold_area (GtkWidget *grid, game_t *game, config_info_t *config)
{
  (void)game;
  GtkWidget *center_pile = gtk_grid_new ();
  gtk_widget_add_css_class (center_pile, "highlight-widget");
  gtk_widget_set_margin_start (center_pile, 60);
  gtk_widget_set_margin_top (center_pile, 60);
  gtk_widget_set_margin_end (center_pile, 60);
  gtk_widget_set_margin_bottom (center_pile, 60);
  gtk_grid_attach (GTK_GRID (grid), center_pile, 1, 1, 1, 1);

  for (int i = NORTH; i <= WEST; i++)
    {
      GtkWidget *card_slot;
      if (i == NORTH || i == SOUTH)
        {
          card_slot = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
        }
      else
        {
          card_slot = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
        }
      gtk_widget_set_halign (card_slot, GTK_ALIGN_CENTER);

      int col[] = { 1, 2, 1, 0 };
      int row[] = { 0, 1, 2, 1 };

      color_t suit = game->current_trick.cards[i].color;
      value_t value = game->current_trick.cards[i].value;
      GtkWidget *card = create_card_from_png (get_suit_full_name (suit),
                                              value_to_string (value), config);

      gtk_box_append (GTK_BOX (card_slot), card);
      gtk_widget_add_css_class (card_slot, "main-background");

      gtk_grid_attach (GTK_GRID (center_pile), card_slot, col[i], row[i], 1,
                       1);
    }
}

void
set_game_area (GtkWidget *layout, game_t *game, config_info_t *config)
{
  GtkWidget *overlay = gtk_overlay_new ();

  GtkWidget *game_area = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (game_area, "game-area"); // Le fond vert
  gtk_widget_set_hexpand (game_area,
                          TRUE); // Elle prend toute la place restante

  gtk_overlay_set_child (GTK_OVERLAY (overlay), game_area);
  gtk_box_append (GTK_BOX (layout), overlay);

  // game->phase = PHASE_PLAY;
  game->current_player = SOUTH;

  // On remet ta grille au milieu de la zone de jeu
  GtkWidget *grid = gtk_grid_new ();
  int grid_width = (12 * CARD_OVERLAP) + CARD_WIDTH + (2 * CARD_HEIGHT) + 100;
  gtk_widget_set_size_request (grid, grid_width, -1);
  gtk_widget_set_hexpand (grid, FALSE);
  gtk_widget_set_vexpand (grid, FALSE);
  gtk_widget_set_halign (grid, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (grid, GTK_ALIGN_CENTER);
  gtk_box_append (GTK_BOX (game_area), grid);

  card_data_t *disp_data = g_new0 (card_data_t, 1);
  disp_data->grid = grid;
  disp_data->game = game;
  disp_data->config = config;

  // On lie le signal au rafraîchissement de la grille
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_CARD_PLAYED,
                            G_CALLBACK (on_card_played_signal), disp_data);

  // On attache les data au widget grid pour que g_free soit appelé à la
  // destruction
  g_object_set_data_full (G_OBJECT (grid), "display-data", disp_data, g_free);

  update_game_display (grid, game, config);
  set_bidding_table (overlay, game, config);
}
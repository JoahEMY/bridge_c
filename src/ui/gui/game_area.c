#include "ui/gui/game_area.h"
#include "ai/ai.h"
#include "core/card.h"
#include "ui/cli/command.h"
#include "ui/gui/bidding_table.h"
#include "ui/gui/command.h"

typedef struct card_data
{
  game_t *game;
  card_t card_played;
  GtkWidget *grid;
  config_info_t *config;
  int client_socket;
} card_data_t;

/* Return the direction that should sit at the bottom (SOUTH display slot).
 * Network: always me_absolute.
 * Local, one human: fixed to that human player.
 * Local, multiple humans (hot-seat): rotate with current_player. */
static direction_t
get_local_player (const game_t *game, const config_info_t *config)
{
  if (config->server_fd >= 0)
    return game->me_absolute;

  int human_count = 0;
  direction_t human_dir = SOUTH;
  for (int i = 0; i < 4; i++)
    {
      if (!game->player_list[i].is_ai)
        {
          human_count++;
          human_dir = (direction_t)i;
        }
    }
  if (human_count == 1)
    return human_dir;

  return game->current_player;
}

void
update_game_display (GtkWidget *grid, game_t *game, config_info_t *config)
{
  if (config && config->settings.debug)
    g_print ("[DEBUG] update_game_display: Clearing and redrawing grid.\n");

  clear_container (grid);
  set_fold_area (grid, game, config);

  direction_t local = get_local_player (game, config);

  /* For each display slot find the absolute direction that belongs there:
     abs_at(slot) = (slot + local + 2) % 4 */
  direction_t at_north = (direction_t)((NORTH + local + 2) % 4);
  direction_t at_east = (direction_t)((EAST + local + 2) % 4);
  direction_t at_south = (direction_t)((SOUTH + local + 2) % 4);
  direction_t at_west = (direction_t)((WEST + local + 2) % 4);

  add_hand_to_grid (grid, game, at_north, NORTH, 1, 0, config);
  add_hand_to_grid (grid, game, at_south, SOUTH, 1, 2, config);
  add_hand_to_grid (grid, game, at_east, EAST, 2, 1, config);
  add_hand_to_grid (grid, game, at_west, WEST, 0, 1, config);
}

void
on_card_played_signal (gpointer user_data)
{
  card_data_t *data = (card_data_t *)user_data;

  if (data->config && data->config->verbose)
    g_print (
        "[INFO] Signal 'card-played' received. Refreshing the game board.\n");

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
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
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
add_hand_to_grid (GtkWidget *grid, game_t *game, direction_t abs_pos,
                  direction_t display_pos, int col, int row,
                  config_info_t *config)
{
  /* display_pos: the visual slot (N/E/S/W) — drives rotation, clickability.
     abs_pos:     the absolute direction — drives which hand/data to use. */
  gboolean is_vertical = (display_pos == EAST || display_pos == WEST);
  gboolean is_reversed
      = (display_pos != SOUTH && !config->open_game && game->dummy != abs_pos);
  bool can_play = (game->phase == PHASE_PLAY);

  GtkWidget *hand_fixed = gtk_fixed_new ();
  gtk_widget_add_css_class (hand_fixed, "highlight-widget");
  gtk_widget_add_css_class (hand_fixed, "hand");
  gtk_widget_set_sensitive (hand_fixed, can_play);

  int y_offset = display_pos == SOUTH ? CARD_HEIGHT * 0.15 : 0;
  int w_offset = (display_pos == EAST || display_pos == WEST)
                     ? CARD_HEIGHT * 0.15
                     : CARD_WIDTH * 0.15;

  hand_t *hand = &game->player_list[abs_pos].hand;
  card_t *card_list = get_card_list_from_hand (*hand, config);
  int count = hand_count (hand);

  if (config && config->settings.debug)
    g_print ("[DEBUG] Drawing hand for %s (%d cards)\n",
             direction_to_string (abs_pos), count);

  for (int i = 0; i < count; i++)
    {
      card_data_t *card_data = g_new0 (card_data_t, 1);
      if (display_pos == SOUTH)
        {
          card_data->game = game;
          card_data->card_played = card_list[i];
          card_data->grid = grid;
          card_data->config = config;
        }
      GtkWidget *card_img = create_hand_card_widget (
          card_list[i], is_reversed, display_pos, CARD_WIDTH, CARD_HEIGHT,
          card_data, config);

      // Calculate the position within GtkFixed
      int x = is_vertical ? 0 : i * CARD_OVERLAP;
      int y = is_vertical ? i * CARD_OVERLAP : 0;

      gtk_fixed_put (GTK_FIXED (hand_fixed), card_img, x + w_offset,
                     y + y_offset);
    }

  // Set the overall container size so the Grid knows what to do
  int total_w = is_vertical ? CARD_WIDTH : (count * CARD_OVERLAP) + CARD_WIDTH;
  int total_h
      = is_vertical ? (count * CARD_OVERLAP) + CARD_HEIGHT : CARD_HEIGHT;
  gtk_widget_set_size_request (hand_fixed, total_w, total_h);
  if (config && config->verbose)
    printf ("[INFO] %s : TOTAL WIDTH = %d, TOTAL HEIGHT = %d\n",
            direction_to_string (abs_pos), total_w, total_h);

  // Automatic alignment based on position
  gtk_widget_set_halign (hand_fixed, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (hand_fixed, GTK_ALIGN_CENTER);

  gtk_grid_attach (GTK_GRID (grid), hand_fixed, col, row, 1, 1);
}

void
set_fold_area (GtkWidget *grid, game_t *game, config_info_t *config)
{
  GtkWidget *center_pile = gtk_grid_new ();
  gtk_widget_add_css_class (center_pile, "highlight-widget");
  gtk_widget_set_margin_start (center_pile, 60);
  gtk_widget_set_margin_top (center_pile, 60);
  gtk_widget_set_margin_end (center_pile, 60);
  gtk_widget_set_margin_bottom (center_pile, 60);
  gtk_grid_attach (GTK_GRID (grid), center_pile, 1, 1, 1, 1);

  direction_t local = get_local_player (game, config);

  int slot_col[] = { 1, 2, 1, 0 };
  int slot_row[] = { 0, 1, 2, 1 };

  for (int i = NORTH; i <= WEST; i++)
    {
      direction_t rel = get_relative_position ((direction_t)i, local);

      GtkWidget *card_slot;
      if (rel == NORTH || rel == SOUTH)
        card_slot = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
      else
        card_slot = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

      gtk_widget_set_halign (card_slot, GTK_ALIGN_CENTER);

      /* Only render a card image when a card has actually been played here.
         id == -1 means the slot is empty (trick reset or not yet played). */
      if (game->current_trick.cards[i].id != -1)
        {
          color_t suit = game->current_trick.cards[i].color;
          value_t value = game->current_trick.cards[i].value;
          GtkWidget *card = create_card_from_png (
              get_suit_full_name (suit), value_to_string (value), config);
          gtk_box_append (GTK_BOX (card_slot), card);
        }

      gtk_widget_add_css_class (card_slot, "main-background");

      gtk_grid_attach (GTK_GRID (center_pile), card_slot, slot_col[rel],
                       slot_row[rel], 1, 1);
    }
}

/* ============================================================
 * Game-over dialog
 * ============================================================ */

typedef struct
{
  game_t *game;
  config_info_t *config;
} game_over_data_t;

static void
on_game_over_response (GObject *source, GAsyncResult *res, gpointer user_data)
{
  GtkAlertDialog *dialog = GTK_ALERT_DIALOG (source);
  game_over_data_t *data = (game_over_data_t *)user_data;
  int choice = gtk_alert_dialog_choose_finish (dialog, res, NULL);

  if (choice == 0) /* New Game */
    {
      game_reset (data->game, data->config);
      apply_config_to_game (data->game, data->config);
      game_deal (data->game);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
    }

  g_free (data);
  g_object_unref (dialog);
}

static void
show_game_over_dialog (game_t *game, config_info_t *config)
{
  score_result_t s = game_calculate_score (game);
  int ns
      = game_get_tricks_won (game, NORTH) + game_get_tricks_won (game, SOUTH);
  int ew = game_get_tricks_won (game, EAST) + game_get_tricks_won (game, WEST);
  bool declarer_is_ns = (game->declarer == NORTH || game->declarer == SOUTH);

  /* Update cumulative scores */
  if (declarer_is_ns)
    game->ns_score += s.declarer_total;
  else
    game->ew_score += s.declarer_total;

  char msg[512];
  if (game->contract_level == 0)
    {
      snprintf (msg, sizeof (msg),
                "Passed out — no contract.\n"
                "NS: %d tricks   EW: %d tricks",
                ns, ew);
    }
  else
    {
      bool made = (s.overtricks >= 0);
      snprintf (msg, sizeof (msg),
                "Contract: %d%s by %s\n"
                "Tricks — NS: %d   EW: %d\n"
                "%s\n\n"
                "Score %s: %+d\n"
                "Cumulative — NS: %d   EW: %d",
                game->contract_level, color_to_string (game->trump),
                direction_to_string (game->declarer), ns, ew,
                made ? "Contract made!" : "Contract defeated!",
                declarer_is_ns ? "NS" : "EW", s.declarer_total, game->ns_score,
                game->ew_score);
    }

  GtkAlertDialog *alert = gtk_alert_dialog_new ("%s", msg);
  const char *buttons[] = { "New Game", "Close", NULL };
  gtk_alert_dialog_set_buttons (alert, buttons);
  gtk_alert_dialog_set_default_button (alert, 0);
  gtk_alert_dialog_set_cancel_button (alert, 1);

  game_over_data_t *data = g_new0 (game_over_data_t, 1);
  data->game = game;
  data->config = config;

  GtkWindow *parent = gtk_application_get_active_window (
      GTK_APPLICATION (g_application_get_default ()));
  gtk_alert_dialog_choose (alert, parent, NULL, on_game_over_response, data);
}

static void
check_game_over (gpointer user_data)
{
  card_data_t *disp = (card_data_t *)user_data;
  if (disp->game->phase == PHASE_FINISHED)
    show_game_over_dialog (disp->game, disp->config);
}

/* ============================================================
 * AI turn scheduling
 * ============================================================ */

typedef struct
{
  game_t *game;
  config_info_t *config;
  GtkWidget *grid;
} ai_turn_data_t;

/* Return true when the AI should act right now. */
static bool
is_ai_turn_now (const game_t *g)
{
  if (g->phase == PHASE_FINISHED)
    return false;
  if (g->phase == PHASE_BIDDING)
    return g->player_list[g->current_player].is_ai;
  if (g->phase == PHASE_PLAY)
    {
      if (g->current_player == g->dummy)
        return g->player_list[g->declarer].is_ai;
      return g->player_list[g->current_player].is_ai;
    }
  return false;
}

/* GTK idle callback: performs one AI move then removes itself.
 * The signal emitted at the end will retrigger scheduling for the next
 * turn if that one is also an AI turn. */
static gboolean
ai_take_turn (gpointer user_data)
{
  ai_turn_data_t *data = (ai_turn_data_t *)user_data;
  game_t *g = data->game;
  config_info_t *config = data->config;

  if (!is_ai_turn_now (g))
    {
      g_free (data);
      return G_SOURCE_REMOVE;
    }

  if (g->phase == PHASE_BIDDING)
    {
      direction_t ai_player = g->current_player;
      bid_t bid = ai_select_bid (g);
      if (!game_add_bid (g, bid))
        {
          bid_t pass = { ai_player, BID_PASS, 0, CLUB };
          game_add_bid (g, pass);
        }
      if (config && config->verbose)
        g_print ("[AI] %s bids\n", direction_to_string (ai_player));
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
    }
  else if (g->phase == PHASE_PLAY)
    {
      direction_t ai_player = g->current_player;
      bool saved_is_ai = g->player_list[ai_player].is_ai;
      if (ai_player == g->dummy)
        g->player_list[ai_player].is_ai = true;

      card_t card = ai_select_card (g);
      g->player_list[ai_player].is_ai = saved_is_ai;

      bool played = (card.id != -1 && game_play_card (g, ai_player, card));
      if (!played)
        {
          /* Fallback: first legal card */
          const hand_t *hand = &g->player_list[ai_player].hand;
          for (int suit = CLUB; suit <= SPADE && !played; suit++)
            for (int bit = 0; bit <= 12 && !played; bit++)
              if (hand->suits[suit] & (1u << bit))
                {
                  card_t c = card_create ((color_t)suit, (value_t)(bit + 2));
                  if (game_is_legal_move (g, ai_player, c)
                      && game_play_card (g, ai_player, c))
                    played = true;
                }
        }

      if (config && config->verbose)
        g_print ("[AI] %s plays\n", direction_to_string (ai_player));

      update_game_display (data->grid, g, config);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
    }

  g_free (data);
  return G_SOURCE_REMOVE;
}

/* Called after every bid-made / card-played signal.
 * Schedules an AI move at idle priority if the new current player is AI. */
static void
schedule_ai_if_needed (gpointer user_data)
{
  card_data_t *disp = (card_data_t *)user_data;
  if (!is_ai_turn_now (disp->game))
    return;
  ai_turn_data_t *ai_data = g_new0 (ai_turn_data_t, 1);
  ai_data->game = disp->game;
  ai_data->config = disp->config;
  ai_data->grid = disp->grid;
  g_idle_add (ai_take_turn, ai_data);
}

void
set_game_area (GtkWidget *layout, game_t *game, config_info_t *config)
{
  GtkWidget *overlay = gtk_overlay_new ();

  GtkWidget *game_area = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (game_area, "game-area");
  gtk_widget_set_hexpand (game_area, TRUE);

  gtk_overlay_set_child (GTK_OVERLAY (overlay), game_area);
  gtk_box_append (GTK_BOX (layout), overlay);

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

  /* Refresh board on any card play or end-of-trick */
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_CARD_PLAYED,
                            G_CALLBACK (on_card_played_signal), disp_data);

  /* Schedule AI move after each human (or AI) action */
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_CARD_PLAYED,
                            G_CALLBACK (schedule_ai_if_needed), disp_data);
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_BID_MADE,
                            G_CALLBACK (schedule_ai_if_needed), disp_data);

  /* Show game-over dialog when the phase reaches PHASE_FINISHED */
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_CARD_PLAYED,
                            G_CALLBACK (check_game_over), disp_data);
  g_signal_connect_swapped (g_application_get_default (), SIGNAL_BID_MADE,
                            G_CALLBACK (check_game_over), disp_data);

  g_object_set_data_full (G_OBJECT (grid), "display-data", disp_data, g_free);

  update_game_display (grid, game, config);
  set_bidding_table (overlay, game, config);

  /* Kick off AI if the very first player to act is AI */
  schedule_ai_if_needed (disp_data);
}

#include "ui/gui/command.h"

/* Reset the game state without changing the memory address */
void
game_reset (game_t *game, config_info_t *config)
{
  if (config->verbose)
    g_print ("[INFO] Resetting game state...\n");

  // 1. Reset phases and scores
  game->phase = PHASE_BIDDING;
  game->current_player = game->dealer;
  game->bid_count = 0;
  game->played_trick_count = 0;

  // 2. Clear hands
  for (int i = 0; i < 4; i++)
    {
      hand_init (&game->player_list[i].hand);
      game->player_list[i].tricks_won = 0;
    }

  game_deal (game);
}

/* Data structure to pass both game and config to the shortcut callback */
typedef struct
{
  game_t *game;
  config_info_t *config;
} ShortcutData;

/**
 * @brief Universal callback for all GUI shortcuts.
 * @param widget The window where the shortcut was triggered.
 * @param args GVariant containing the action ID string.
 * @param data Pointer to ShortcutData (game + config).
 */
static gboolean
on_shortcut_activated (GtkWidget *widget, GVariant *args, gpointer data)
{
  ShortcutData *sd = (ShortcutData *)data;
  const char *action_id = g_variant_get_string (args, NULL);

  // DEBUG: Trace the raw event for developers
  if (sd->config->debug)
    g_print ("[DEBUG] Shortcut triggered: GVariant ID '%s'\n", action_id);

  /* Dispatch actions based on the ID string */
  if (strcmp (action_id, "quit") == 0)
    {
      gtk_window_close (GTK_WINDOW (widget));
    }
  else if (strcmp (action_id, "new_game") == 0)
    {
      game_reset (sd->game, sd->config);
    }
  else if (strcmp (action_id, "save_game") == 0)
    {
      // TODO: game_save(sd->game);
    }
  /* Add other cases: load_game, settings, info, undo, redo, pause, hint */

  return TRUE; // Shortcut handled successfully
}

/**
 * @brief Configures all keyboard shortcuts for the main window.
 * @param window The GTK window to attach shortcuts to.
 * @param game Pointer to the game state.
 * @param config Pointer to the software configuration.
 */
void
set_shortcuts (GtkWidget *window, game_t *game, config_info_t *config)
{
  if (config->verbose)
    g_print ("[INFO] Registering keyboard shortcuts...\n");

  /* Allocate data on the heap so it survives after this function returns */
  ShortcutData *sd = g_new0 (ShortcutData, 1);
  sd->game = game;
  sd->config = config;

  /* Create a shortcut controller for the window */
  GtkEventController *controller = gtk_shortcut_controller_new ();
  gtk_widget_add_controller (window, controller);

  /* Shortcut mapping table */
  struct
  {
    const char *key;
    const char *id;
  } shortcuts[]
      = { { "<Control>n", "new_game" },  { "<Control>l", "load_game" },
          { "<Control>s", "save_game" }, { "<Control>comma", "settings" },
          { "<Control>i", "info" },      { "<Control>q", "quit" },
          { "<Control>u", "undo" },      { "<Control>r", "redo" },
          { "<Control>p", "pause" },     { "<Control>h", "hint" } };

  for (int i = 0; i < 10; i++)
    {
      /* Parse the accelerator string (e.g. <Control>q) */
      GtkShortcutTrigger *trigger
          = gtk_shortcut_trigger_parse_string (shortcuts[i].key);

      if (!trigger)
        {
          if (config->debug)
            g_warning ("[DEBUG] Failed to parse shortcut trigger: %s",
                       shortcuts[i].key);
          continue;
        }

      /* Create action with callback and data */
      GtkShortcutAction *action
          = gtk_callback_action_new (on_shortcut_activated, sd, NULL);
      GtkShortcut *shortcut = gtk_shortcut_new (trigger, action);

      /* Attach the action ID as a GVariant argument */
      gtk_shortcut_set_arguments (shortcut,
                                  g_variant_new_string (shortcuts[i].id));

      /* Register the shortcut into the controller */
      gtk_shortcut_controller_add_shortcut (
          GTK_SHORTCUT_CONTROLLER (controller), shortcut);

      if (config->debug)
        g_print ("[DEBUG] Shortcut bound: %s -> %s\n", shortcuts[i].key,
                 shortcuts[i].id);
    }
}
#include "ui/gui/command.h"
#include "core/save.h"
#include "ui/gui/bidding_table.h"

/* Data structure to pass both game and config to the shortcut callback */
typedef struct
{
  game_t *game;
  config_info_t *config;
  GtkWidget *window;
} ShortcutData;

typedef enum
{
  ACTION_SAVE,
  ACTION_LOAD
} file_action_t;

typedef struct
{
  ShortcutData *sd;
  file_action_t action;
} FileDialogData;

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
}

static void
on_file_dialog_response (GObject *source_object, GAsyncResult *res,
                         gpointer user_data)
{
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  FileDialogData *fdd = (FileDialogData *)user_data;
  GFile *file;

  // On récupère le fichier selon l'action
  if (fdd->action == ACTION_SAVE)
    file = gtk_file_dialog_save_finish (dialog, res, NULL);
  else
    file = gtk_file_dialog_open_finish (dialog, res, NULL);

  if (file)
    {
      char *path = g_file_get_path (file);

      if (fdd->action == ACTION_SAVE)
        {
          save_to_file (fdd->sd->game, path);
          g_print ("[INFO] Game saved: %s\n", path);
        }
      else
        {
          load_from_file (fdd->sd->game, path);
          // On rafraîchit tout l'affichage après le chargement
          g_signal_emit_by_name (g_application_get_default (), "bid-made");
          g_signal_emit_by_name (g_application_get_default (),
                                 SIGNAL_CARD_PLAYED);
          g_print ("[INFO] Game loaded: %s\n", path);
        }

      g_free (path);
      g_object_unref (file);
    }
  g_free (fdd); // On libère la petite structure de transport
}

static void
launch_file_dialog (GtkWidget *parent, ShortcutData *sd, file_action_t action)
{
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  FileDialogData *fdd = g_new0 (FileDialogData, 1);
  fdd->sd = sd;
  fdd->action = action;

  if (action == ACTION_SAVE)
    {
      gtk_file_dialog_set_title (dialog, "Save Game");
      gtk_file_dialog_save (dialog, GTK_WINDOW (parent), NULL,
                            on_file_dialog_response, fdd);
    }
  else
    {
      gtk_file_dialog_set_title (dialog, "Load Game");
      gtk_file_dialog_open (dialog, GTK_WINDOW (parent), NULL,
                            on_file_dialog_response, fdd);
    }
}

static void
on_quit_dialog_response (GObject *source_object, GAsyncResult *res,
                         gpointer user_data)
{
  GtkAlertDialog *dialog = GTK_ALERT_DIALOG (source_object);
  int response = gtk_alert_dialog_choose_finish (dialog, res, NULL);
  ShortcutData *sd = (ShortcutData *)user_data;

  switch (response)
    {
    case 0: // "Sauvegarder"
      // On lance le dialogue de sauvegarde que nous avons factorisé plus tôt
      launch_file_dialog (GTK_WIDGET (sd->window), sd, ACTION_SAVE);
      break;

    case 1: // "Quitter sans sauvegarder"
      g_application_quit (G_APPLICATION (g_application_get_default ()));
      break;

    default: // "Annuler" ou fermeture de la boîte
      break;
    }
}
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
  sd->window = widget;
  const char *action_id = g_variant_get_string (args, NULL);

  // DEBUG: Trace the raw event for developers
  if (sd->config->debug)
    g_print ("[DEBUG] Shortcut triggered: GVariant ID '%s'\n", action_id);

  /* Dispatch actions based on the ID string */
  if (strcmp (action_id, "quit") == 0)
    {
      GtkAlertDialog *alert = gtk_alert_dialog_new (
          "Voulez-vous sauvegarder avant de quitter ?");

      const char *buttons[]
          = { "Sauvegarder", "Quitter sans sauvegarder", "Annuler", NULL };
      gtk_alert_dialog_set_buttons (alert, buttons);

      gtk_alert_dialog_set_default_button (alert, 0);
      gtk_alert_dialog_set_cancel_button (alert, 2);

      gtk_alert_dialog_choose (alert, GTK_WINDOW (widget), NULL,
                               on_quit_dialog_response, sd);
    }
  else if (strcmp (action_id, "new_game") == 0)
    {
      game_reset (sd->game, sd->config);
      game_deal (sd->game);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
      if (sd->config->verbose)
        g_print ("[INFO] New Game started and UI refreshed.\n");
    }
  else if (strcmp (action_id, "save_game") == 0)
    {
      launch_file_dialog (widget, sd, ACTION_SAVE);
    }
  else if (strcmp (action_id, "load_game") == 0)
    {
      launch_file_dialog (widget, sd, ACTION_LOAD);
    }
  else if (strcmp (action_id, "undo") == 0)
    {
      game_undo (sd->game);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
    }
  else if (strcmp (action_id, "redo") == 0)
    {

      game_redo (sd->game);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
    }
  /* Add other cases: settings, info, pause, hint */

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
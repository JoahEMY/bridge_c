#include "ui/gui/command.h"
#include "core/save.h"
#include "ui/gui/bidding_table.h"
#include <gtk/gtk.h>

/**
 * @struct ShortcutData
 * @brief Context passed to shortcut callbacks to access game state and global
 * config.
 */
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

/**
 * @struct FileDialogData
 * @brief Wrapped data for asynchronous file dialog responses.
 */
typedef struct
{
  ShortcutData *sd;
  file_action_t action;
} FileDialogData;

/**
 * @brief Resets the game state while maintaining the same memory address for
 * UI consistency.
 */
void
game_reset (game_t *game, config_info_t *config)
{
  if (config->verbose)
    g_print ("[INFO] Resetting game state to initial bidding phase...\n");

  /* Reset main game logic counters and phases */
  set_game_phase (game, PHASE_BIDDING);
  game->current_player = game->dealer;
  game->bid_count = 0;
  game->played_trick_count = 0;
  free_undo (game);
  free_redo (game);

  /* Re-initialize player hands and trick scores */
  for (int i = 0; i < 4; i++)
    {
      hand_init (&game->player_list[i].hand);
      game->player_list[i].tricks_won = 0;
    }

  if (config->settings.debug)
    g_print ("[DEBUG] Game reset complete: Phase = %d, Dealer = %d\n",
             game->phase, game->dealer);
}

/**
 * @brief Callback for file dialog responses (Load/Save).
 * Handles file path retrieval and triggers UI refreshes on success.
 */
static void
on_file_dialog_response (GObject *source_object, GAsyncResult *res,
                         gpointer user_data)
{
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  FileDialogData *fdd = (FileDialogData *)user_data;
  GFile *file;
  GError *error = NULL;

  /* Retrieve the file handle from the async operation */
  if (fdd->action == ACTION_SAVE)
    file = gtk_file_dialog_save_finish (dialog, res, &error);
  else
    file = gtk_file_dialog_open_finish (dialog, res, &error);

  if (error)
    {
      g_warning ("[DEBUG] File dialog error: %s", error->message);
      g_error_free (error);
    }
  else if (file)
    {
      char *path = g_file_get_path (file);

      if (fdd->action == ACTION_SAVE)
        {
          if (save_to_file (fdd->sd->game, path))
            if (fdd->sd->config->verbose)
              g_print ("[INFO] Game successfully saved to: %s\n", path);
        }
      else
        {
          if (load_from_file (fdd->sd->game, path))
            {
              if (fdd->sd->config->verbose)
                g_print ("[INFO] Game successfully loaded from: %s\n", path);
              /* Sync the UI with the newly loaded data */
              g_signal_emit_by_name (g_application_get_default (), "bid-made");
              g_signal_emit_by_name (g_application_get_default (),
                                     SIGNAL_CARD_PLAYED);
            }
        }

      g_free (path);
      g_object_unref (file);
    }

  g_free (fdd); /* Cleanup task-specific data */
}

/**
 * @brief Instantiates a modern GTK4 file dialog for IO operations.
 */
static void
launch_file_dialog (GtkWidget *parent, ShortcutData *sd, file_action_t action)
{
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  FileDialogData *fdd = g_new0 (FileDialogData, 1);
  fdd->sd = sd;
  fdd->action = action;

  if (action == ACTION_SAVE)
    {
      if (sd->config->settings.debug)
        g_print ("[DEBUG] Launching Save dialog...\n");
      gtk_file_dialog_set_title (dialog, "Save Bridge Game");
      gtk_file_dialog_save (dialog, GTK_WINDOW (parent), NULL,
                            on_file_dialog_response, fdd);
    }
  else
    {
      if (sd->config->settings.debug)
        g_print ("[DEBUG] Launching Load dialog...\n");
      gtk_file_dialog_set_title (dialog, "Load Bridge Game");
      gtk_file_dialog_open (dialog, GTK_WINDOW (parent), NULL,
                            on_file_dialog_response, fdd);
    }
}

/**
 * @brief Handles the user's choice from the exit confirmation alert.
 */
static void
on_quit_dialog_response (GObject *source_object, GAsyncResult *res,
                         gpointer user_data)
{
  GtkAlertDialog *dialog = GTK_ALERT_DIALOG (source_object);
  int response = gtk_alert_dialog_choose_finish (dialog, res, NULL);
  ShortcutData *sd = (ShortcutData *)user_data;

  switch (response)
    {
    case 0: /* Save choice */
      if (sd->config->verbose)
        g_print ("[INFO] User chose to save before quitting.\n");
      launch_file_dialog (GTK_WIDGET (sd->window), sd, ACTION_SAVE);
      break;

    case 1: /* Quit anyway */
      if (sd->config->verbose)
        g_print ("[INFO] Quitting without saving...\n");
      g_application_quit (G_APPLICATION (g_application_get_default ()));
      break;

    default: /* Cancel/Dismiss */
      if (sd->config->settings.debug)
        g_print ("[DEBUG] Quit aborted by user.\n");
      break;
    }
}

/**
 * @brief Centralized callback for all keyboard shortcuts.
 * Dispatches logic based on the action ID string.
 */
static gboolean
on_shortcut_activated (GtkWidget *widget, GVariant *args, gpointer data)
{
  ShortcutData *sd = (ShortcutData *)data;
  sd->window = widget; /* Sync active window context */
  const char *action_id = g_variant_get_string (args, NULL);

  if (sd->config->settings.debug)
    g_print ("[DEBUG] Shortcut activated: Action ID = '%s'\n", action_id);

  if (strcmp (action_id, "quit") == 0)
    {
      GtkAlertDialog *alert
          = gtk_alert_dialog_new ("Do you want to save before quitting?");
      const char *buttons[]
          = { "Save", "Quit without saving", "Cancel", NULL };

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
      /* Notify UI to re-render bidding table and cards */
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);

      if (sd->config->verbose)
        g_print ("[INFO] Starting a fresh game. UI updated.\n");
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
      if (game_undo (sd->game))
        {
          if (sd->config->verbose)
            g_print ("[INFO] Undo successful.\n");
          g_signal_emit_by_name (g_application_get_default (),
                                 SIGNAL_CARD_PLAYED);
          g_signal_emit_by_name (g_application_get_default (),
                                 SIGNAL_BID_MADE);
        }
    }
  else if (strcmp (action_id, "redo") == 0)
    {
      if (game_redo (sd->game))
        {
          if (sd->config->verbose)
            g_print ("[INFO] Redo successful.\n");
          g_signal_emit_by_name (g_application_get_default (),
                                 SIGNAL_CARD_PLAYED);
          g_signal_emit_by_name (g_application_get_default (),
                                 SIGNAL_BID_MADE);
        }
    }

  return TRUE; /* Event consumed */
}

/**
 * @brief Registers and binds keyboard shortcuts to the window controller.
 */
void
set_shortcuts (GtkWidget *window, game_t *game, config_info_t *config)
{
  if (config->verbose)
    g_print ("[INFO] Setting up keyboard shortcuts...\n");

  /* Persistence: Allocate ShortcutData on heap to outlive this setup function
   */
  ShortcutData *sd = g_new0 (ShortcutData, 1);
  sd->game = game;
  sd->config = config;

  GtkEventController *controller = gtk_shortcut_controller_new ();
  gtk_widget_add_controller (window, controller);

  /* Mapping table for cleaner iteration */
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
      GtkShortcutTrigger *trigger
          = gtk_shortcut_trigger_parse_string (shortcuts[i].key);

      if (!trigger)
        {
          g_warning ("[DEBUG] Critical: Failed to parse accelerator '%s'",
                     shortcuts[i].key);
          continue;
        }

      /* Create action calling our dispatcher with ShortcutData as context */
      GtkShortcutAction *action
          = gtk_callback_action_new (on_shortcut_activated, sd, NULL);
      GtkShortcut *shortcut = gtk_shortcut_new (trigger, action);

      /* Pass action ID as a GVariant string parameter to the callback */
      gtk_shortcut_set_arguments (shortcut,
                                  g_variant_new_string (shortcuts[i].id));

      gtk_shortcut_controller_add_shortcut (
          GTK_SHORTCUT_CONTROLLER (controller), shortcut);

      if (config->settings.debug)
        g_print ("[DEBUG] Bound shortcut: %-15s -> %s\n", shortcuts[i].key,
                 shortcuts[i].id);
    }
}
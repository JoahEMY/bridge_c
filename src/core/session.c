#include "core/session.h"
#include <stdlib.h>
#include <string.h>

session_t *
session_new (config_info_t *config)
{
  session_t *session = calloc (1, sizeof (session_t));
  if (!session)
    return NULL;

  session->config = config;
  return session;
}

void
session_free (session_t *session)
{
  if (!session)
    return;

  /* Detect if current_game is already in history to avoid double free */
  bool current_in_history = false;
  for (int i = 0; i < session->games_count; i++)
    {
      if (session->games_history[i] == session->current_game)
        {
          current_in_history = true;
          break;
        }
    }

  if (session->current_game && !current_in_history)
    game_free (session->current_game);

  for (int i = 0; i < session->games_count; i++)
    {
      if (session->games_history[i])
        {
          game_free (session->games_history[i]);
        }
    }
  free (session->games_history);
  free (session);
}

void
session_add_game (session_t *session, game_t *game)
{
  if (!session || !game)
    return;

  /* Idempotency check: don't add the same game twice */
  for (int i = 0; i < session->games_count; i++)
    {
      if (session->games_history[i] == game)
        return;
    }

  /* Resize history array if needed */
  if (session->games_count >= session->max_history)
    {
      int new_max = (session->max_history == 0) ? 4 : session->max_history * 2;
      game_t **new_hist
          = realloc (session->games_history, sizeof (game_t *) * new_max);
      if (!new_hist)
        return;
      session->games_history = new_hist;
      session->max_history = new_max;
    }

  session->games_history[session->games_count++] = game;
}

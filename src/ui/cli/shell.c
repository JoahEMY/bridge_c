#define _GNU_SOURCE
#include "ai/ai.h"
#include "core/game.h"
#include "core/save.h"
#include "network/client.h"
#include "ui/cli/cli.h"
#include "ui/cli/command.h"
#include "utils/i18n.h"
#include "utils/utils.h"

#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Execute all pending AI turns until a human player's turn.
 *
 * Loops while the current player is an AI, making bids or playing cards
 * automatically. Stops when it's a human's turn or the game ends.
 *
 * @param g       The current game state.
 * @param config  CLI configuration (for verbose output).
 */
static void
handle_ai_turns (game_t *g, config_info_t *config)
{
  if (g == NULL || g->phase == PHASE_FINISHED)
    return;

  /* In play phase, check if current player is dummy with AI declarer */
  bool is_ai_turn = g->player_list[g->current_player].is_ai;
  if (g->phase == PHASE_PLAY && g->current_player == g->dummy)
    {
      /* Dummy is controlled by declarer, not by dummy's is_ai flag */
      is_ai_turn = g->player_list[g->declarer].is_ai;
    }

  while (is_ai_turn && g->phase != PHASE_FINISHED)
    {
      direction_t ai_player = g->current_player;

      if (g->phase == PHASE_BIDDING)
        {
          bid_t bid = ai_select_bid (g);

          /* Always show AI bids */
          if (bid.type == BID_PASS)
            fprintf (stdout, _ ("[AI] %s bids: PASS\n"),
                     direction_to_string (ai_player));
          else if (bid.type == BID_DOUBLE)
            fprintf (stdout, _ ("[AI] %s bids: DOUBLE\n"),
                     direction_to_string (ai_player));
          else if (bid.type == BID_REDOUBLE)
            fprintf (stdout, _ ("[AI] %s bids: REDOUBLE\n"),
                     direction_to_string (ai_player));
          else
            fprintf (stdout, _ ("[AI] %s bids: %d%s\n"),
                     direction_to_string (ai_player), bid.level,
                     color_to_string (bid.strain));

          if (!game_add_bid (g, bid))
            {
              /* Fallback to pass if bid is invalid */
              bid_t pass = { ai_player, BID_PASS, 0, CLUB };
              game_add_bid (g, pass);
              if (config && config->verbose)
                fprintf (stdout,
                         "[AI] %s: Invalid bid, falling back to PASS\n",
                         direction_to_string (ai_player));
            }
        }
      else if (g->phase == PHASE_PLAY)
        {
          if (config && config->settings.debug)
            {
              fprintf (stdout, "[DEBUG] ai_player=%s, dummy=%s, declarer=%s\n",
                       direction_to_string (ai_player),
                       direction_to_string (g->dummy),
                       direction_to_string (g->declarer));
              fprintf (stdout,
                       "[DEBUG] ai_player.is_ai=%d, declarer.is_ai=%d\n",
                       g->player_list[ai_player].is_ai,
                       g->player_list[g->declarer].is_ai);
            }

          /* If dummy is playing, temporarily set is_ai flag to satisfy AI
           * precondition */
          bool saved_is_ai = g->player_list[ai_player].is_ai;
          if (ai_player == g->dummy)
            {
              if (config && config->settings.debug)
                fprintf (stdout, "[DEBUG] Setting dummy.is_ai = true\n");
              g->player_list[ai_player].is_ai = true;
            }

          if (config && config->settings.debug)
            fprintf (stdout, "[DEBUG] About to call ai_select_card...\n");

          card_t card = ai_select_card (g);

          if (config && config->settings.debug)
            fprintf (stdout, "[DEBUG] ai_select_card returned card.id=%d\n",
                     card.id);

          /* Restore original is_ai flag */
          g->player_list[ai_player].is_ai = saved_is_ai;

          /* Check if AI returned invalid card, fallback to first legal card */
          if (card.id == -1 || !game_play_card (g, ai_player, card))
            {
              if (config && config->verbose)
                fprintf (
                    stdout,
                    "[AI] %s: AI returned invalid card, trying fallback\n",
                    direction_to_string (ai_player));

              /* Find first legal card as fallback */
              const hand_t *hand = &g->player_list[ai_player].hand;
              bool found = false;
              for (int suit = CLUB; suit <= SPADE && !found; suit++)
                for (int bit = 0; bit <= 12 && !found; bit++)
                  if (hand->suits[suit] & (1u << bit))
                    {
                      card_t c
                          = card_create ((color_t)suit, (value_t)(bit + 2));
                      if (game_is_legal_move (g, ai_player, c)
                          && game_play_card (g, ai_player, c))
                        {
                          if (config && config->verbose)
                            fprintf (stdout,
                                     "[AI] %s plays (fallback): %s%s\n",
                                     direction_to_string (ai_player),
                                     value_to_string (c.value),
                                     color_to_string (c.color));
                          found = true;
                        }
                    }

              if (!found)
                {
                  if (config && config->verbose)
                    fprintf (stdout, "[AI] %s: No legal moves found!\n",
                             direction_to_string (ai_player));
                  break;
                }
            }
          else
            {
              /* Always show AI plays */
              fprintf (stdout, _ ("[AI] %s plays: %s%s\n"),
                       direction_to_string (ai_player),
                       value_to_string (card.value),
                       color_to_string (card.color));
            }
        }
      else
        {
          break;
        }
      /* Recalculate is_ai_turn for next iteration */
      is_ai_turn = g->player_list[g->current_player].is_ai;
      if (g->phase == PHASE_PLAY && g->current_player == g->dummy)
        {
          is_ai_turn = g->player_list[g->declarer].is_ai;
        }
    }
}

static int
handle_game_action (game_t *g, char *arg, config_info_t *config)
{
  if (g->phase == PHASE_BIDDING)
    {
      int lvl;
      color_t suit;
      if (!strcmp (arg, "P") || !strcmp (arg, "PASS"))
        {
          return game_add_bid (g, (bid_t){ game_get_current_player (g),
                                           BID_PASS, 0, UNKNOWN_SUIT });
        }

      if (!strcmp (arg, "X"))
        {
          bid_t b
              = { game_get_current_player (g), BID_DOUBLE, 0, UNKNOWN_SUIT };
          if (!game_add_bid (g, b))
            return fprintf (stderr, _ ("ERROR: invalid double\n")), 0;
          return 1;
        }

      if (!strcmp (arg, "XX"))
        {
          bid_t b
              = { game_get_current_player (g), BID_REDOUBLE, 0, UNKNOWN_SUIT };
          if (!game_add_bid (g, b))
            return fprintf (stderr, _ ("ERROR: invalid redouble\n")), 0;
          return 1;
        }

      if (parse_bid (arg, &lvl, &suit, config))
        {
          bid_t b = { game_get_current_player (g), BID_CALL, lvl, suit };

          if (!game_add_bid (g, b))
            {
              return fprintf (stderr, _ ("ERROR: invalid bid command\n")), 0;
            }

          if (lvl > g->contract_level
              || (lvl == g->contract_level && suit > g->trump))
            {
              g->contract_level = lvl;
              g->trump = suit;
            }
          return 1;
        }
    }
  else if (g->phase == PHASE_PLAY)
    {
      card_t card;
      if (parse_card (arg, &card, config))
        {
          if (game_play_card (g, game_get_current_player (g), card))
            {
              return 1;
            }
          fprintf (stderr, _ ("ERROR: Invalid move\n"));
        }
    }
  return -1; // No match found
}

int
execute_command (char *line, game_t **game, config_info_t *config)
{
  /* Early exit if the input line is empty or NULL */
  if (line == NULL)
    {
      return 0;
    }

  if (config && config->settings.debug)
    fprintf (stdout, "[DEBUG] Shell received line: '%s'\n", line);

  char *argv[MAX_ARGS];
  int argc = 0;

  /* Tokenize the input string using spaces and newlines as delimiters */
  char *separator = " \n\r\t";
  argc = tokenize (line, argv, separator, config);
  if (argc == 0)
    {
      return 0;
    }

  /* 1. Check if the first argument matches a known command in the command
   * table
   */
  for (int i = 0; command_table[i].name != NULL; i++)
    {
      if (strcmp (argv[0], command_table[i].name) == 0)
        {
          if (config && config->settings.debug)
            fprintf (stdout, "[DEBUG] Dispatching to command: %s\n", argv[0]);

          /* Execute the command's associated function */
          int result = command_table[i].function (argc, argv, game, config);

          /* After commands that may change game state, let AI play */
          handle_ai_turns (*game, config);

          return result;
        }
    }
  int action_res;
  if (config->server_addr != NULL)
    {
      /* NETWORK MODE: Do not apply the action locally,
         send it to the server instead! */
      action_res = handle_network_action (line, *game, config);
    }
  else
    {
      /* MODE LOCAL : On garde ton comportement actuel */
      action_res = handle_game_action (*game, argv[0], config);
    }
  if (action_res != -1)
    {
      if (config && config->verbose && action_res == 1)
        fprintf (stdout, "[INFO] Action '%s' executed successfully.\n",
                 argv[0]);

      /* After human action, let AI players take their turns */
      handle_ai_turns (*game, config);

      return 0;
    }

  /* 3. If neither a command nor a valid card format was found */
  fprintf (stderr,
           _ ("ERROR: Unknown command '%s'. Type 'help' to see all supported "
              "commands.\n"),
           argv[0]);

  return 0;
}

char *
search_in_history (const char *search)
{
  if (!search)
    {
      return NULL;
    }

  HIST_ENTRY **hist_list = history_list ();
  if (hist_list)
    {
      for (int i = history_length - 1; i >= 0; i--)
        {
          if (strncmp (hist_list[i]->line, search, strlen (search)) == 0)
            {
              return hist_list[i]->line;
            }
        }
    }
  return NULL;
}

char *
command_generator (const char *text, int state)
{
  static int list_index, len;
  const char *name;

  if (!state)
    {
      list_index = 0;
      len = strlen (text);
    }

  while ((name = command_table[list_index].name))
    {
      list_index++;
      if (strncmp (name, text, len) == 0)
        {
          return strdup (name);
        }
    }
  return NULL;
}

char *
sub_command_generator (const char *text, int state)
{
  static int list_index, len;
  const char *name;

  if (!state)
    {
      list_index = 0;
      len = strlen (text);
    }

  while ((name = sub_cmds[list_index].name))
    {
      list_index++;
      if (strncmp (name, text, len) == 0)
        {
          return strdup (name);
        }
    }
  return NULL;
}

char **
command_completion (const char *text, int start, int end)
{
  (void)end;
  rl_attempted_completion_over = 1;

  if (start == 0)
    {
      return rl_completion_matches (text, command_generator);
    }

  if (start > 0 && strncmp (rl_line_buffer, "show", 4) == 0)
    {
      return rl_completion_matches (text, sub_command_generator);
    }
  return NULL;
}

static void
print_turn_context (const game_t *g, bool open_game)
{
  if (g == NULL || g->phase == PHASE_FINISHED)
    return;

  direction_t cur = game_get_current_player (g);
  printf (_ ("\n=== %s's turn [%s] ===\n"), direction_to_string (cur),
          g->phase == PHASE_BIDDING ? _ ("Bidding") : _ ("Play"));

  if (g->phase == PHASE_BIDDING)
    {
      int count;
      const bid_t *bids = game_get_bids (g, &count);
      if (count > 0)
        {
          int start = (count > 8) ? count - 8 : 0;
          printf (_ ("Bids:"));
          for (int i = start; i < count; i++)
            {
              bid_t b = bids[i];
              if (b.type == BID_PASS)
                printf ("  %s:P", direction_to_string (b.bidder));
              else if (b.type == BID_DOUBLE)
                printf ("  %s:X", direction_to_string (b.bidder));
              else if (b.type == BID_REDOUBLE)
                printf ("  %s:XX", direction_to_string (b.bidder));
              else
                printf ("  %s:%d%s", direction_to_string (b.bidder), b.level,
                        color_to_string (b.strain));
            }
          printf ("\n");
        }
    }
  else
    {
      printf (_ ("Contract: %d%s by %s\n"), g->contract_level,
              color_to_string (g->trump), direction_to_string (g->declarer));
      int ns = game_get_tricks_won (g, NORTH) + game_get_tricks_won (g, SOUTH);
      int ew = game_get_tricks_won (g, EAST) + game_get_tricks_won (g, WEST);
      printf (_ ("Tricks \xe2\x80\x94 NS: %d  EW: %d\n"), ns, ew);

      const trick_t *t = game_get_current_trick (g);

      /* Count actually played cards (those with valid id) */
      int cards_played = 0;
      for (int p = 0; p < 4; p++)
        if (t->cards[p].id != -1)
          cards_played++;

      if (cards_played > 0)
        {
          printf (_ ("Table:"));
          direction_t d = t->leader;
          for (int i = 0; i < 4; i++)
            {
              if (t->cards[d].id != -1)
                {
                  card_t c = t->cards[d];
                  printf ("  %s:%s%s", direction_to_string (d),
                          value_to_string (c.value),
                          color_to_string (c.color));
                }
              d = get_next_player (d);
            }
          printf ("\n");
        }
    }

  if (open_game)
    {
      for (int i = 0; i < 4; i++)
        {
          direction_t di = (direction_t)i;
          printf ("%s:\n", direction_to_string (di));
          print_hand (*game_get_hand (g, di));
        }
    }
  else
    {
      printf (_ ("Hand:\n"));
      print_hand (*game_get_hand (g, cur));
    }
}

int
launch_cli (config_info_t *config, game_t *game)
{
  if (config && config->verbose)
    fprintf (stdout, "[INFO] Entering CLI mode...\n");

  printf (_ ("--- Bridge CLI Mode ---\n"));
  printf (_ ("Type 'help' for commands or 'exit' to quit.\n"));

  char *line;
  int stop = 0;
  config->games_played = 0;
  bool was_finished = false;

  if (!config->game_name)
    {
      game = game_new ();
      game_deal (game);
    }
  else
    {
      game = game_new ();
      if (game != NULL && !load_from_file (game, config->game_name))
        {
          fprintf (stderr,
                   _ ("ERROR: Failed to load '%s'. Starting new game.\n"),
                   config->game_name);
          game_init (game);
          game_deal (game);
        }
      /* If loaded successfully, cards are already dealt from save file */
    }

  apply_config_to_game (game, config);

  /* Let AI play if it starts first */
  handle_ai_turns (game, config);

  rl_attempted_completion_function = command_completion;
  while (!stop)
    {
      if (game != NULL && game_is_finished (game))
        {
          if (!was_finished)
            {
              was_finished = true;
              config->games_played++;
              printf (_ ("\n[INFO] Game is finished!\n"));
              score_result_t s = game_calculate_score (game);
              int ns = game_get_tricks_won (game, NORTH)
                       + game_get_tricks_won (game, SOUTH);
              int ew = game_get_tricks_won (game, EAST)
                       + game_get_tricks_won (game, WEST);
              bool declarer_is_ns
                  = (game->declarer == NORTH || game->declarer == SOUTH);
              const char *declarer_side = declarer_is_ns ? "NS" : "EW";
              if (declarer_is_ns)
                game->ns_score += s.declarer_total;
              else
                game->ew_score += s.declarer_total;
              printf (_ ("Contract: %d%s by %s \xe2\x80\x94 Tricks NS: %d  "
                         "EW: %d\n"),
                      game->contract_level, color_to_string (game->trump),
                      direction_to_string (game->declarer), ns, ew);
              printf (_ ("Score %s: %d (total NS: %d  EW: %d)\n"),
                      declarer_side, s.declarer_total, game->ns_score,
                      game->ew_score);

              if (config->max_games > 0
                  && config->games_played >= config->max_games)
                {
                  printf (_ ("\n=== Session over (%d games) ===\n"),
                          config->max_games);
                  if (game->ns_score > game->ew_score)
                    printf (_ ("Winner: NS  (%d vs %d)\n"), game->ns_score,
                            game->ew_score);
                  else if (game->ew_score > game->ns_score)
                    printf (_ ("Winner: EW  (%d vs %d)\n"), game->ew_score,
                            game->ns_score);
                  else
                    printf (_ ("Tie: NS %d  EW %d\n"), game->ns_score,
                            game->ew_score);
                  printf (_ ("Type 'new' to start a new session.\n"));
                }
              else
                printf (_ ("Type 'new' to start another.\n"));
            }
        }
      else
        {
          was_finished = false;
        }

      if (game != NULL && !game_is_finished (game))
        print_turn_context (game, config->open_game && config->settings.debug);
      line = readline (">> ");

      if (!line)
        {
          /* EOF reached (Ctrl+D) */
          break;
        }

      if (*line)
        {
          if (line[0] == '+')
            {
              char *search = line + 1; // skip the +
              char *found = search_in_history (search);

              if (found)
                {
                  fprintf (stdout, _ ("found in history: %s\n"), found);
                }
              else
                {
                  fprintf (stdout,
                           _ ("no command in history starting with %s\n"),
                           search);
                }
            }
          else
            {
              add_history (line);
              stop = execute_command (line, &game, config);
            }
        }

      free (line);
    }
  if (config && config->verbose)
    fprintf (stdout, "[INFO] CLI session ended. Goodbye!\n");

  game_free (game);
  return 0;
}

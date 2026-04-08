/**
 * @file iterative.c
 * @brief Iterative deepening ExpectiMinimax (F33).
 */

#include "ai/iterative.h"
#include "ai/ai_view.h"
#include "ai/determinization.h"
#include "ai/expectiminimax.h"
#include "ai/search_config.h"
#include "ui/utils/utils.h"
#include <float.h>
#include <stdio.h>
#include <string.h>

card_t
best_play_iterative (const ai_view_t *view, search_config_t *cfg)
{
  if (cfg->debug)
    {
      fprintf (stdout, "[DEBUG] best_play_iterative: ENTRY\n");
      fprintf (stdout,
               "[DEBUG]   view->ai_player=%s, view->current_player=%s\n",
               direction_to_string (view->ai_player),
               direction_to_string (view->current_player));
      fprintf (stdout, "[DEBUG]   view->declarer=%s, dummy=%s\n",
               direction_to_string (view->declarer),
               direction_to_string (get_partner (view->declarer)));
    }

  search_context_t ctx = search_context_build (view);

  if (cfg->debug)
    fprintf (stdout, "[DEBUG]   search_context_build complete\n");

  /* Build root sim node to collect legal moves */
  sim_node_t root;
  memset (&root, 0, sizeof (root));

  if (cfg->debug)
    {
      fprintf (stdout, "[DEBUG]   Building root sim_node:\n");
      fprintf (stdout,
               "[DEBUG]     Setting hands[%s] = view->own_hand (%d cards)\n",
               direction_to_string (view->ai_player),
               hand_count (&view->own_hand));
      fprintf (stdout,
               "[DEBUG]     Setting hands[%s] = view->dummy_hand (%d cards)\n",
               direction_to_string (get_partner (view->declarer)),
               hand_count (&view->dummy_hand));
    }

  root.hands[view->ai_player] = view->own_hand;
  root.hands[get_partner (view->declarer)] = view->dummy_hand;
  root.current_trick = view->current_trick;
  root.current_player = view->current_player;
  root.tricks_ns = view->tricks_won[NORTH] + view->tricks_won[SOUTH];
  root.tricks_ew = view->tricks_won[EAST] + view->tricks_won[WEST];

  if (cfg->debug)
    fprintf (
        stdout,
        "[DEBUG]   Root sim_node built, calling sim_legal_moves_pub...\n");

  card_t legal[13];
  int n = sim_legal_moves_pub (&root, &ctx, legal);

  if (cfg->debug)
    fprintf (stdout, "[DEBUG]   sim_legal_moves_pub returned %d legal moves\n",
             n);

  if (n == 0)
    {
      if (cfg->debug)
        fprintf (stdout, "[DEBUG]   No legal moves, returning invalid card\n");
      card_t inv = { .id = -1 };
      return inv;
    }
  if (n == 1)
    {
      if (cfg->debug)
        fprintf (stdout,
                 "[DEBUG]   Only 1 legal move, returning it immediately\n");
      return legal[0];
    }

  if (cfg->debug)
    fprintf (
        stdout,
        "[DEBUG]   %d legal moves found, starting iterative deepening...\n",
        n);

  /* Determine if the root player is MAX (declarer/dummy) or MIN (defender) */
  direction_t dummy_dir = get_partner (view->declarer);
  bool is_max = (view->current_player == view->declarer
                 || view->current_player == dummy_dir);

  card_t best_card = legal[0];

  for (int depth = 1; depth <= cfg->max_depth; depth++)
    {
      if (cfg->debug)
        fprintf (stdout, "[DEBUG]   Starting depth %d...\n", depth);

      if (search_time_exceeded (cfg))
        break;

      float totals[13];
      memset (totals, 0, sizeof (totals));
      bool complete = true;

      for (int w = 0; w < N_WORLDS; w++)
        {
          if (cfg->debug && w == 0)
            fprintf (stdout, "[DEBUG]     Sampling %d worlds...\n", N_WORLDS);

          if (search_time_exceeded (cfg))
            {
              complete = false;
              break;
            }

          if (cfg->debug && w == 0)
            fprintf (stdout, "[DEBUG]     About to call sample_world...\n");

          sim_node_t world = sample_world (view);

          if (cfg->debug && w == 0)
            fprintf (stdout,
                     "[DEBUG]     sample_world returned, testing %d moves\n",
                     n);

          for (int i = 0; i < n; i++)
            {
              if (search_time_exceeded (cfg))
                {
                  complete = false;
                  break;
                }

              sim_node_t next = world;

              if (cfg->debug && w == 0 && i == 0)
                fprintf (stdout,
                         "[DEBUG]       About to call "
                         "expectiminimax_from_card for first move...\n");

              /* Apply card manually — reuse sim_apply_card via expectiminimax
               */
              totals[i] += expectiminimax_from_card (&next, &ctx, legal[i],
                                                     depth, cfg);

              if (cfg->debug && w == 0 && i == 0)
                fprintf (
                    stdout,
                    "[DEBUG]       expectiminimax_from_card returned %.2f\n",
                    totals[i]);
            }
        }

      if (complete)
        {
          int best = 0;
          for (int i = 1; i < n; i++)
            {
              bool better = is_max ? (totals[i] > totals[best])
                                   : (totals[i] < totals[best]);
              if (better)
                best = i;
            }
          best_card = legal[best];
          printf ("[iterative] depth %d — best: %c%d\n", depth,
                  "CDHS"[best_card.color], best_card.value);
        }
    }

  return best_card;
}

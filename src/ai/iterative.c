/**
 * @file iterative.c
 * @brief Iterative deepening ExpectiMinimax (F33).
 */

#include "ai/iterative.h"
#include "ai/ai_view.h"
#include "ai/determinization.h"
#include "ai/expectiminimax.h"
#include "ai/search_config.h"
#include <float.h>
#include <stdio.h>
#include <string.h>

card_t
best_play_iterative (const ai_view_t *view, search_config_t *cfg)
{
  search_context_t ctx = search_context_build (view);

  /* Build root sim node to collect legal moves */
  sim_node_t root;
  memset (&root, 0, sizeof (root));
  root.hands[view->ai_player] = view->own_hand;
  root.hands[get_partner (view->declarer)] = view->dummy_hand;
  root.current_trick = view->current_trick;
  root.current_player = view->current_player;
  root.tricks_ns = view->tricks_won[NORTH] + view->tricks_won[SOUTH];
  root.tricks_ew = view->tricks_won[EAST] + view->tricks_won[WEST];

  card_t legal[13];
  int n = sim_legal_moves_pub (&root, &ctx, legal);

  if (n == 0)
    {
      card_t inv = { .id = -1 };
      return inv;
    }
  if (n == 1)
    return legal[0];

  card_t best_card = legal[0];

  for (int depth = 1; depth <= cfg->max_depth; depth++)
    {
      if (search_time_exceeded (cfg))
        break;

      float totals[13];
      memset (totals, 0, sizeof (totals));
      bool complete = true;

      for (int w = 0; w < N_WORLDS; w++)
        {
          if (search_time_exceeded (cfg))
            {
              complete = false;
              break;
            }

          sim_node_t world = sample_world (view);

          for (int i = 0; i < n; i++)
            {
              if (search_time_exceeded (cfg))
                {
                  complete = false;
                  break;
                }

              sim_node_t next = world;
              /* Apply card manually — reuse sim_apply_card via expectiminimax
               */
              totals[i] += expectiminimax_from_card (&next, &ctx, legal[i],
                                                     depth, cfg);
            }
        }

      if (complete)
        {
          int best = 0;
          for (int i = 1; i < n; i++)
            if (totals[i] > totals[best])
              best = i;
          best_card = legal[best];
          printf ("[iterative] depth %d — best: %c%d\n", depth,
                  "CDHS"[best_card.color], best_card.value);
        }
    }

  return best_card;
}

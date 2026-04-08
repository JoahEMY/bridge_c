/**
 * @file pimc.c
 * @brief Perfect Information Monte Carlo (F35) on ai_view_t.
 */

#include "ai/pimc.h"
#include "ai/ai_view.h"
#include "ai/determinization.h"
#include "ai/expectiminimax.h"
#include "ai/search_config.h"
#include <float.h>
#include <stdio.h>
#include <string.h>

card_t
best_play_pimc (const ai_view_t *view, search_config_t *cfg, int n_samples)
{
  search_context_t ctx = search_context_build (view);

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

  float totals[13];
  memset (totals, 0, sizeof (totals));

  int done = 0;
  for (int s = 0; s < n_samples; s++)
    {
      if (search_time_exceeded (cfg))
        {
          printf ("[pimc] time after %d/%d samples\n", done, n_samples);
          break;
        }

      sim_node_t world = sample_world (view);

      for (int i = 0; i < n; i++)
        {
          if (search_time_exceeded (cfg))
            break;
          totals[i] += expectiminimax_from_card (&world, &ctx, legal[i],
                                                 cfg->max_depth, cfg);
        }
      done++;
    }

  direction_t dummy_dir = get_partner (view->declarer);
  bool is_max = (view->current_player == view->declarer
                 || view->current_player == dummy_dir);

  int best = 0;
  for (int i = 1; i < n; i++)
    {
      bool better
          = is_max ? (totals[i] > totals[best]) : (totals[i] < totals[best]);
      if (better)
        best = i;
    }

  return legal[best];
}

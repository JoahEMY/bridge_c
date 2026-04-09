/**
 * @file ismcts.c
 * @brief Information Set MCTS (F36) on ai_view_t + sim_node_t.
 */

#include "ai/ismcts.h"
#include "ai/ai_view.h"
#include "ai/determinization.h"
#include "ai/expectiminimax.h"
#include "ai/search_config.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ismcts_node_t *
ismcts_node_new (card_t card, direction_t player, ismcts_node_t *parent)
{
  ismcts_node_t *n = calloc (1, sizeof (ismcts_node_t));
  if (!n)
    return NULL;
  n->card = card;
  n->player = player;
  n->parent = parent;
  n->availability = 0;
  return n;
}

void
ismcts_free_tree (ismcts_node_t *node)
{
  if (!node)
    return;
  for (int i = 0; i < node->n_children; i++)
    ismcts_free_tree (node->children[i]);
  free (node);
}

float
ismcts_ucb_score (const ismcts_node_t *node)
{
  if (node->visits == 0)
    return FLT_MAX;
  return node->total_score / (float)node->visits
         + ISMCTS_UCB_C
               * sqrtf (logf ((float)node->availability)
                        / (float)node->visits);
}

static bool
card_in_legal (card_t c, const card_t *legal, int n)
{
  for (int i = 0; i < n; i++)
    if (card_is_equal (c, legal[i]))
      return true;
  return false;
}

static bool
fully_expanded (const ismcts_node_t *node, const card_t *legal, int n)
{
  for (int i = 0; i < n; i++)
    {
      bool found = false;
      for (int j = 0; j < node->n_children; j++)
        if (card_is_equal (node->children[j]->card, legal[i]))
          {
            found = true;
            break;
          }
      if (!found)
        return false;
    }
  return true;
}

static ismcts_node_t *
selection (ismcts_node_t *node, sim_node_t *world, const search_context_t *ctx)
{
  card_t legal[13];
  int n = sim_legal_moves_pub (world, ctx, legal);

  while (n > 0 && fully_expanded (node, legal, n))
    {
      for (int i = 0; i < node->n_children; i++)
        if (card_in_legal (node->children[i]->card, legal, n))
          node->children[i]->availability++;

      ismcts_node_t *best = NULL;
      float best_ucb = -FLT_MAX;
      for (int i = 0; i < node->n_children; i++)
        {
          if (!card_in_legal (node->children[i]->card, legal, n))
            continue;
          float ucb = ismcts_ucb_score (node->children[i]);
          if (ucb > best_ucb)
            {
              best_ucb = ucb;
              best = node->children[i];
            }
        }
      if (!best)
        break;

      /* Apply the selected card to the world */
      *world = sim_apply_card_pub (world, ctx, best->card);
      node = best;
      n = sim_legal_moves_pub (world, ctx, legal);
    }
  return node;
}

static ismcts_node_t *
expansion (ismcts_node_t *node, sim_node_t *world, const search_context_t *ctx)
{
  card_t legal[13];
  int n = sim_legal_moves_pub (world, ctx, legal);

  card_t unexplored[13];
  int nu = 0;
  for (int i = 0; i < n; i++)
    {
      bool found = false;
      for (int j = 0; j < node->n_children; j++)
        if (card_is_equal (node->children[j]->card, legal[i]))
          {
            found = true;
            break;
          }
      if (!found)
        unexplored[nu++] = legal[i];
    }
  if (nu == 0)
    return node;

  card_t chosen = unexplored[rand () % nu];
  ismcts_node_t *child = ismcts_node_new (chosen, world->current_player, node);
  if (!child)
    return node;
  child->availability = 1;
  node->children[node->n_children++] = child;
  *world = sim_apply_card_pub (world, ctx, chosen);
  return child;
}

static float
simulation (sim_node_t world, const search_context_t *ctx,
            const search_config_t *cfg)
{
  card_t legal[13];
  int n;
  while ((n = sim_legal_moves_pub (&world, ctx, legal)) > 0)
    world = sim_apply_card_pub (&world, ctx, legal[rand () % n]);

  return (float)cfg->ai->heuristic (&world, ctx);
}

static void
backprop (ismcts_node_t *node, float score)
{
  while (node)
    {
      node->visits++;
      node->total_score += score;
      node = node->parent;
    }
}

card_t
best_play_ismcts (const ai_view_t *view, search_config_t *cfg)
{
  search_context_t ctx = search_context_build (view);

  sim_node_t root_node;
  memset (&root_node, 0, sizeof (root_node));
  root_node.hands[view->ai_player] = view->own_hand;
  root_node.hands[get_partner (view->declarer)] = view->dummy_hand;
  root_node.current_trick = view->current_trick;
  root_node.current_player = view->current_player;
  root_node.tricks_ns = view->tricks_won[NORTH] + view->tricks_won[SOUTH];
  root_node.tricks_ew = view->tricks_won[EAST] + view->tricks_won[WEST];

  card_t legal[13];
  int n = sim_legal_moves_pub (&root_node, &ctx, legal);
  if (n == 0)
    {
      card_t inv = { .id = -1 };
      return inv;
    }
  if (n == 1)
    return legal[0];

  card_t root_card = { .id = -1 };
  ismcts_node_t *root
      = ismcts_node_new (root_card, view->current_player, NULL);
  if (!root)
    return legal[0];

  int iters = 0;
  while (!search_time_exceeded (cfg))
    {
      sim_node_t world = sample_world (view);
      ismcts_node_t *node = selection (root, &world, &ctx);
      node = expansion (node, &world, &ctx);
      float score = simulation (world, &ctx, cfg);
      backprop (node, score);
      iters++;
    }

  printf ("[ismcts] %d iterations\n", iters);

  ismcts_node_t *best = NULL;
  int best_vis = -1;
  for (int i = 0; i < root->n_children; i++)
    {
      if (!card_in_legal (root->children[i]->card, legal, n))
        continue;
      if (root->children[i]->visits > best_vis)
        {
          best_vis = root->children[i]->visits;
          best = root->children[i];
        }
    }

  card_t result = best ? best->card : legal[0];
  ismcts_free_tree (root);
  return result;
}

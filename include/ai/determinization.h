/**
 * @file determinization.h
 * @brief Simple determinisation for imperfect-information bridge (F34).
 *
 * Implements the "simple determinisation" technique: the cards unknown
 * to the AI (view->unseen_cards) are shuffled randomly and distributed
 * to the hidden players, respecting the known-void constraints derived
 * from the play history (view->known_void).
 *
 * Only four constraints are enforced:
 *  1. The AI's own hand is never touched (view->own_hand).
 *  2. The dummy's hand is never touched (view->dummy_hand, visible).
 *  3. Each hidden player receives exactly view->cards_left[p] cards.
 *  4. A player known void in a suit (view->known_void[p][suit] != 0)
 *     will not receive cards of that suit (best-effort, fallback exists).
 *
 * No auction inference or defensive signal analysis is applied beyond
 * what is already encoded in view->known_void by ai_view_build().
 *
 * The returned sim_node_t has all four hands fully set and is ready
 * to be passed directly to expectiminimax().
 *
 * @note srand() must be called once by the application before using
 *       this function (typically in main.c via settings.random_seed).
 *
 * @see ai_view.h               ai_view_t, sim_node_t
 * @see ai_view.c               ai_view_build() — builds known_void
 *                              and unseen_cards
 * @see search/expectiminimax.h Consumes the returned sim_node_t
 * @see search/pimc.h           Calls sample_world() per PIMC sample
 * @see search/ismcts.h         Calls sample_world() per ISMCTS iteration
 * @see search/iterative.h      Calls sample_world() per depth iteration
 */

#ifndef BRIDGE_AI_DETERMINIZATION_H
#define BRIDGE_AI_DETERMINIZATION_H

#include "ai/ai_view.h"

/* ------------------------------------------------------------------ */
/*  Constants                                                           */
/* ------------------------------------------------------------------ */

/**
 * @brief Number of worlds sampled per best_play_expecti() call.
 *
 * Higher values improve card selection quality at the cost of speed.
 * 50 is a practical default for real-time play at depth 5-10.
 * Can be overridden at compile time with -DN_WORLDS=<value>.
 */
#ifndef N_WORLDS
#define N_WORLDS 50
#endif

/* ------------------------------------------------------------------ */
/*  Public API                                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief Generate a fully-determined world from the AI's view.
 *
 * Procedure:
 *  1. Copy view->own_hand and view->dummy_hand directly (known hands).
 *  2. Collect view->unseen_cards into a flat array.
 *  3. Shuffle with Fisher-Yates (rand()).
 *  4. Distribute to hidden players (everyone except ai_player and dummy):
 *     - First pass  : assign cards that do not violate known_void.
 *     - Second pass : fill any remaining slots unrestricted (fallback).
 *  5. Populate sim_node_t: current_trick, current_player,
 *     tricks_ns and tricks_ew from view->tricks_won[].
 *
 * The returned sim_node_t is stack-allocated (value copy).
 * The caller's ai_view_t is never modified.
 *
 * @param view  Root AI view built by ai_view_build(). Must not be NULL.
 *              Relevant fields used:
 *               - ai_player      : AI's direction (hand never shuffled).
 *               - declarer       : used to derive dummy direction.
 *               - own_hand       : AI's hand (copied as-is).
 *               - dummy_hand     : dummy's hand (copied as-is).
 *               - dummy_visible  : must be true during PHASE_PLAY.
 *               - unseen_cards   : pool of cards to distribute.
 *               - known_void[][] : void constraints per player/suit.
 *               - cards_left[]   : cards each player must hold.
 *               - current_trick  : trick currently in progress.
 *               - current_player : whose turn it is.
 *               - tricks_won[]   : tricks won per direction so far.
 *
 * @return  sim_node_t with all four hands assigned and game state set.
 *          If view->unseen_cards is empty (end of deal), hidden hands
 *          are empty — which is correct for the final trick resolution.
 *
 * @pre  view != NULL
 * @pre  view->dummy_visible == true  (PHASE_PLAY only)
 * @pre  srand() has been called at application startup
 */
sim_node_t sample_world (const ai_view_t *view);

#endif /* BRIDGE_AI_DETERMINIZATION_H */

/**
 * @file heuristic.h
 * @brief Heuristic evaluation function interface for ExpectiMinimax.
 *
 * Defines the common interface shared by all three AI heuristics and
 * the automatic selector that chooses between them based on the
 * Chicago bridge context (vulnerability, score, deal number).
 *
 * Three play philosophies are available:
 *  - Opportunist : maximises raw Chicago score, targets game and slam.
 *  - Defensive   : minimises risk of going down, secures safe contracts.
 *  - Strategist  : controls game flow via entries, danger hand and squeeze.
 *
 * All three functions share the same signature so they can be stored
 * as a heuristic_func_t pointer and swapped transparently inside the
 * search algorithms.
 *
 * Naming conventions follow the project standard: typedef + _t suffix,
 * snake_case, GNU style.
 *
 * @see opportunist.h
 * @see defensive.h
 * @see strategist.h
 * @see search/expectiminimax.h
 */

#ifndef BRIDGE_AI_HEURISTIC_H
#define BRIDGE_AI_HEURISTIC_H
#include "ai/ai_view.h"
#include "core/game.h"
#include "core/type.h"

/* ------------------------------------------------------------------ */
/*  Heuristic function type                                             */
/* ------------------------------------------------------------------ */

/**
 * @brief Pointer to a heuristic evaluation function.
 *
 * Evaluates a simulation node from the declarer's perspective.
 * Higher values are better for the declarer's side.
 *
 * @param node  Fully-determined sim node (all hands known).
 * @param ctx   Immutable search context (trump, contract, vulnerability).
 * @return      Integer score. Positive favours the declarer's side.
 */
typedef int (*heuristic_func_t) (const sim_node_t *node,
                                 const search_context_t *ctx);

/* ------------------------------------------------------------------ */
/*  Heuristic type enumeration                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief Identifier for each available heuristic.
 *
 * AI_AUTO is a meta-value resolved at runtime to one of the three
 * concrete heuristics by select_heuristic().
 */
typedef enum ai_heuristic_type
{
  AI_OPPORTUNIST = 0, /**< Maximise Chicago score; chase game and slam. */
  AI_DEFENSIVE = 1,   /**< Minimise penalty risk; never go down. */
  AI_STRATEGIST = 2,  /**< Control entries, danger hand, squeeze pressure. */
  AI_AUTO = 3         /**< Automatic selection based on Chicago context. */
} ai_heuristic_type_t;

/* ------------------------------------------------------------------ */
/*  AI configuration record                                             */
/* ------------------------------------------------------------------ */

/**
 * @brief Associates a heuristic type with its evaluation function.
 *
 * One entry per concrete heuristic. Stored in the global ai_table[].
 */
typedef struct ai_config
{
  ai_heuristic_type_t type;   /**< Heuristic identifier. */
  heuristic_func_t heuristic; /**< Pointer to evaluation function. */
  char name[32];              /**< Human-readable label for logging. */
} ai_config_t;

/**
 * @brief Global table of concrete AI configurations.
 *
 * Indexed by ai_heuristic_type_t (0..2). AI_AUTO is not stored here;
 * it resolves to one of these three entries at runtime.
 *
 * Defined in heuristic.c.
 */
extern ai_config_t ai_table[3];

/* ------------------------------------------------------------------ */
/*  Automatic heuristic selector                                        */
/* ------------------------------------------------------------------ */

/**
 * @brief Resolve AI_AUTO to the best heuristic for the current deal.
 *
 * Decision logic (in order of priority):
 *  1. Declarer is vulnerable → AI_DEFENSIVE (penalty too costly).
 *  2. Last deal and declarer's side is trailing → AI_OPPORTUNIST
 *     (nothing to lose, must catch up).
 *  3. Last deal and declarer's side is leading → AI_DEFENSIVE
 *     (protect the lead).
 *  4. Default → AI_STRATEGIST (positional control mid-Chicago).
 *
 * The deal number is derived from state->vulnerability (type.h):
 *  - VULN_NONE → deal 1
 *  - VULN_NS   → deal 2
 *  - VULN_EW   → deal 3
 *  - VULN_ALL  → deal 4
 *
 * @param view   Current game state.
 * @param scores  Cumulative Chicago scores indexed by direction_t [0..3].
 * @return        One of AI_OPPORTUNIST, AI_DEFENSIVE or AI_STRATEGIST.
 *
 * @note Never returns AI_AUTO.s
 */
ai_heuristic_type_t select_heuristic (const ai_view_t *view,
                                      const int scores[4]);

/**
 * @brief Resolve a scoring string from settings_t to an heuristic type.
 *
 * Converts the string stored in settings_t.ai_expecti_scoring:
 *  - "opportunist" → AI_OPPORTUNIST
 *  - "defensive"   → AI_DEFENSIVE
 *  - "strategist"  → AI_STRATEGIST
 *  - NULL or ""    → AI_AUTO
 *
 * @param scoring_str  Value of settings_t.ai_expecti_scoring (may be NULL).
 * @return             Corresponding ai_heuristic_type_t.
 *
 * @see settings_t in core/game.h
 */
ai_heuristic_type_t heuristic_from_string (const char *scoring_str);

#endif /* BRIDGE_AI_HEURISTIC_H */

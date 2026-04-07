/**
 * @file heuristic.c
 * @brief AI config table and automatic heuristic selector.
 */

#include "ai/heuristic.h"
#include "ai/auction.h"
#include "ai/defensive.h"
#include "ai/opportunist.h"
#include "ai/strategist.h"
#include <string.h>

ai_config_t ai_table[3]
    = { { AI_OPPORTUNIST, heuristic_opportunist, "opportunist" },
        { AI_DEFENSIVE, heuristic_defensive, "defensive" },
        { AI_STRATEGIST, heuristic_strategist, "strategist" } };

ai_heuristic_type_t
select_heuristic (const ai_view_t *view, const int scores[4])
{
  direction_t declarer = view->declarer;
  direction_t partner = get_partner (declarer);

  /* Build a minimal game_t-like check using auction helper */
  bool vul = (view->vulnerability == VULN_ALL)
             || (view->vulnerability == VULN_NS
                 && (declarer == NORTH || declarer == SOUTH))
             || (view->vulnerability == VULN_EW
                 && (declarer == EAST || declarer == WEST));

  /* Rule 1: vulnerable → defensive */
  if (vul)
    return AI_DEFENSIVE;

  bool last_deal = (view->vulnerability == VULN_ALL);

  if (last_deal)
    {
      int our_score = scores[declarer] + scores[partner];
      int their_score
          = scores[(declarer + 1) % 4] + scores[(declarer + 3) % 4];

      /* Rule 2: last deal trailing → opportunist */
      if (our_score < their_score)
        return AI_OPPORTUNIST;

      /* Rule 3: last deal leading → defensive */
      return AI_DEFENSIVE;
    }

  /* Rule 4: mid-Chicago, not vulnerable → strategist */
  return AI_STRATEGIST;
}

ai_heuristic_type_t
heuristic_from_string (const char *scoring_str)
{
  if (!scoring_str || scoring_str[0] == '\0')
    return AI_AUTO;

  if (strcmp (scoring_str, "opportunist") == 0)
    return AI_OPPORTUNIST;
  if (strcmp (scoring_str, "defensive") == 0)
    return AI_DEFENSIVE;
  if (strcmp (scoring_str, "strategist") == 0)
    return AI_STRATEGIST;

  return AI_AUTO;
}

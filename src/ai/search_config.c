#include "ai/search_config.h"
#include <time.h>

bool
search_time_exceeded (search_config_t *cfg)
{
  if (cfg->time_exceeded)
    return true;
  if (search_elapsed (cfg) >= cfg->time_limit)
    {
      cfg->time_exceeded = true;
      return true;
    }
  return false;
}

double
search_elapsed (const search_config_t *cfg)
{
  return (double)(clock () - cfg->start_time) / (double)CLOCKS_PER_SEC;
}

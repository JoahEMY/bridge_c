#define _POSIX_C_SOURCE 200809L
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
  struct timespec now;
  clock_gettime (CLOCK_MONOTONIC, &now);
  return (double)(now.tv_sec - cfg->start_time.tv_sec)
         + (double)(now.tv_nsec - cfg->start_time.tv_nsec) * 1e-9;
}

#pragma once

#include <stdio.h>

/**
 * @brief Print perror(what) if step failed.
 *
 * @param[in] ok    Step result.
 * @param[in] what  Step name, e.g. "udp bind()".
 *
 * @return ok as is, so steps chain with &&.
 */
static inline bool check_(const bool ok, const char *const what)
{
  if (!ok) {
    perror(what);
  }

  return ok;
}

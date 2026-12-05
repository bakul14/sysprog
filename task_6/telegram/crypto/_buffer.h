#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Buffer {
  uint8_t *data;
  size_t size;
} Buffer_t;

/**
 * @brief Grow buffer to hold at least size bytes.
 *
 * @param[in,out] self  Buffer.
 * @param[in]     size  Required size.
 *
 * @return Reserve result.
 * @retval true   Buffer holds at least size bytes.
 * @retval false  No memory, buffer is unchanged.
 */
static inline bool buffer_reserve_(Buffer_t *const self, const size_t size)
{
  const bool enough    = (size <= self->size);
  uint8_t *const grown = enough ? nullptr : realloc(self->data, size);
  const bool grew      = (nullptr != grown);

  if (grew) {
    self->data = grown;
    self->size = size;
  } else if (!enough) {
    perror("memory allocation failed in cipher buffer");
  } else {
    /* No actions otherwise */
  }

  return enough || grew;
}

/**
 * @brief Release buffer memory.
 *
 * @param[in,out] self  Buffer.
 */
static inline void buffer_release_(Buffer_t *const self)
{
  free(self->data);
  *self = (Buffer_t){};
}

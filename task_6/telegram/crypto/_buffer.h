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
  if (size > self->size) {
    void *const allocated = realloc(self->data, size);

    if (nullptr != allocated) {
      self->data = allocated;
      self->size = size;
    } else {
      perror("memory allocation failed in cipher buffer");
    }
  }

  return (size <= self->size);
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

#include "_buffer.h"

#include <iso646.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Xor {
  const uint8_t *secret;
  size_t secret_len;
  Buffer_t out;
} Xor_t;

static bool apply_(
  Xor_t *const self,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len)
{
  const bool ok = buffer_reserve_(&self->out, in_len);

  if (ok) {
    for (size_t i = 0U; i < in_len; ++i) {
      const uint8_t key_byte = self->secret[i % self->secret_len];
      self->out.data[i]      = in[i] xor key_byte;
    }
  }

  *out     = ok ? self->out.data : nullptr;
  *out_len = ok ? in_len : 0U;

  return ok;
}

bool xor_cipher_init(void **const ctx, const char *const key)
{
  Xor_t *const self = malloc(sizeof(Xor_t));

  const bool ok = (nullptr != self);

  if (ok) {
    *self = (Xor_t){.secret = (const uint8_t *)key, .secret_len = strlen(key)};
  } else {
    perror("memory allocation failed in xor cipher");
  }

  *ctx = self;

  return ok;
}

void xor_cipher_deinit(void *const ctx)
{
  Xor_t *const self = ctx;

  if (nullptr != self) {
    buffer_release_(&self->out);
  }

  free(self);
}

bool xor_cipher_encrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len)
{
  Xor_t *const self = ctx;

  return apply_(self, in, in_len, out, out_len);
}

bool xor_cipher_decrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len)
{
  Xor_t *const self = ctx;

  return apply_(self, in, in_len, out, out_len);
}

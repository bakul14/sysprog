#include <iso646.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Xor {
  const uint8_t *secret;
  size_t secret_len;
} Xor_t;

static bool apply_(
  const Xor_t *const self,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  for (size_t i = 0U; i < in_len; ++i) {
    const uint8_t key_byte = self->secret[i % self->secret_len];
    out[i]                 = in[i] xor key_byte;
  }

  *out_len = in_len;

  return true;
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
  free(ctx);
}

bool xor_cipher_encrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  const Xor_t *const self = ctx;

  return apply_(self, in, in_len, out, out_len);
}

bool xor_cipher_decrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  const Xor_t *const self = ctx;

  return apply_(self, in, in_len, out, out_len);
}

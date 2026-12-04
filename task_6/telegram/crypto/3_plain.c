#include "cipher.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

bool plain_cipher_init(void **const ctx, const char *const key)
{
  (void)key;

  *ctx = nullptr;

  return true;
}

void plain_cipher_deinit(void *const ctx)
{
  (void)ctx;
}

bool plain_cipher_encrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  (void)ctx;

  memcpy(out, in, in_len);
  *out_len = in_len;

  return true;
}

bool plain_cipher_decrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  (void)ctx;

  memcpy(out, in, in_len);
  *out_len = in_len;

  return true;
}

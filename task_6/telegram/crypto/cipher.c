#include "cipher.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void *xor_cipher_init(const char *const key);

void *aes_cipher_init(const char *const key);

void xor_cipher_deinit(void *const ctx);

void aes_cipher_deinit(void *const ctx);

bool xor_cipher_encrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len);

bool aes_cipher_encrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len);

bool xor_cipher_decrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len);

bool aes_cipher_decrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len);

struct Cipher {
  void *ctx;
  void (*deinit)(void *const ctx);
  bool (*encrypt)(
    const void *const ctx,
    const uint8_t *const in,
    const size_t in_len,
    uint8_t *const out,
    size_t *const out_len);
  bool (*decrypt)(
    const void *const ctx,
    const uint8_t *const in,
    const size_t in_len,
    uint8_t *const out,
    size_t *const out_len);
};

Cipher_t *cipher_init(const CipherType_t type, const char *const key)
{
  const bool key_given = (nullptr != key) && ('\0' != *key);

  Cipher_t *self = key_given ? malloc(sizeof(Cipher_t)) : nullptr;

  const bool allocated = (nullptr != self);

  if (key_given && !allocated) {
    perror("memory allocation failed in cipher");
  }

  if (allocated) {
    switch (type) {
      case CIPHER_TYPE_XOR: {
        *self = (Cipher_t){
          .ctx     = xor_cipher_init(key),
          .deinit  = xor_cipher_deinit,
          .encrypt = xor_cipher_encrypt,
          .decrypt = xor_cipher_decrypt,
        };
        break;
      }
      case CIPHER_TYPE_AES: {
        *self = (Cipher_t){
          .ctx     = aes_cipher_init(key),
          .deinit  = aes_cipher_deinit,
          .encrypt = aes_cipher_encrypt,
          .decrypt = aes_cipher_decrypt,
        };
        break;
      }
      default: {
        *self = (Cipher_t){};
        break;
      }
    }
  }

  const bool ok = allocated && (nullptr != self->ctx);

  if (!ok) {
    free(self);
    self = nullptr;
  }

  return self;
}

void cipher_deinit(Cipher_t *const self)
{
  if (nullptr != self) {
    self->deinit(self->ctx);
  }

  free(self);
}

bool cipher_encrypt(
  const Cipher_t *const self,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  return self->encrypt(self->ctx, in, in_len, out, out_len);
}

bool cipher_decrypt(
  const Cipher_t *const self,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  return self->decrypt(self->ctx, in, in_len, out, out_len);
}

#include "cipher.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

bool xor_cipher_init(void **const ctx, const char *const key);
bool aes_cipher_init(void **const ctx, const char *const key);
bool plain_cipher_init(void **const ctx, const char *const key);

void xor_cipher_deinit(void *const ctx);
void aes_cipher_deinit(void *const ctx);
void plain_cipher_deinit(void *const ctx);

bool xor_cipher_encrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len);
bool aes_cipher_encrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len);
bool plain_cipher_encrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len);

bool xor_cipher_decrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len);
bool aes_cipher_decrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len);
bool plain_cipher_decrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len);

struct Cipher {
  void *ctx;
  void (*deinit)(void *const ctx);
  bool (*encrypt)(
    void *const ctx,
    const uint8_t *const in,
    const size_t in_len,
    const uint8_t **const out,
    size_t *const out_len);
  bool (*decrypt)(
    void *const ctx,
    const uint8_t *const in,
    const size_t in_len,
    const uint8_t **const out,
    size_t *const out_len);
};

Cipher_t *cipher_init(const CipherType_t type, const char *const key)
{
  const bool key_given = (nullptr != key) && ('\0' != *key);
  const bool is_plain  = (CIPHER_TYPE_PLAIN == type);
  const bool key_ok    = is_plain || key_given;

  Cipher_t *self = key_ok ? malloc(sizeof(Cipher_t)) : nullptr;

  const bool allocated = (nullptr != self);

  bool ok = false;

  if (key_ok && !allocated) {
    perror("memory allocation failed in cipher");
  }

  if (allocated) {
    switch (type) {
      case CIPHER_TYPE_XOR: {
        *self = (Cipher_t){
          .deinit  = xor_cipher_deinit,
          .encrypt = xor_cipher_encrypt,
          .decrypt = xor_cipher_decrypt,
        };
        ok = xor_cipher_init(&self->ctx, key);
        break;
      }
      case CIPHER_TYPE_AES: {
        *self = (Cipher_t){
          .deinit  = aes_cipher_deinit,
          .encrypt = aes_cipher_encrypt,
          .decrypt = aes_cipher_decrypt,
        };
        ok = aes_cipher_init(&self->ctx, key);
        break;
      }
      case CIPHER_TYPE_PLAIN: {
        *self = (Cipher_t){
          .deinit  = plain_cipher_deinit,
          .encrypt = plain_cipher_encrypt,
          .decrypt = plain_cipher_decrypt,
        };
        ok = plain_cipher_init(&self->ctx, key);
        break;
      }
      default: {
        ok = false;
        break;
      }
    }
  }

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
  const uint8_t **const out,
  size_t *const out_len)
{
  return self->encrypt(self->ctx, in, in_len, out, out_len);
}

bool cipher_decrypt(
  const Cipher_t *const self,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len)
{
  return self->decrypt(self->ctx, in, in_len, out, out_len);
}

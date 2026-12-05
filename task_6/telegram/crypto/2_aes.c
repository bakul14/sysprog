#include <openssl/aes.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/sha.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

constexpr int k_iv_size = AES_BLOCK_SIZE;

typedef struct Aes {
  uint8_t key[SHA256_DIGEST_LENGTH];
} Aes_t;

static bool check_(const bool ok, const char *const what)
{
  if (!ok) {
    fprintf(stderr, "%s:\n", what);
    ERR_print_errors_fp(stderr);
  }

  return ok;
}

static bool run_(
  const Aes_t *const self,
  const uint8_t *const iv,
  const int enc,
  const uint8_t *const in,
  const int in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  EVP_CIPHER_CTX *const ctx = EVP_CIPHER_CTX_new();

  int update_len = 0;
  int final_len  = 0;

  const bool ok = (nullptr != ctx)
                  && (1 == EVP_CipherInit_ex(ctx, EVP_aes_256_cbc(), nullptr, self->key, iv, enc))
                  && (1 == EVP_CipherUpdate(ctx, out, &update_len, in, in_len))
                  && (1 == EVP_CipherFinal_ex(ctx, &out[update_len], &final_len));

  *out_len = ok ? (size_t)(update_len + final_len) : 0U;

  EVP_CIPHER_CTX_free(ctx);

  return ok;
}

bool aes_cipher_init(void **const ctx, const char *const key)
{
  Aes_t *self = malloc(sizeof(Aes_t));

  unsigned len = 0U;

  const bool allocated = (nullptr != self);

  if (!allocated) {
    perror("memory allocation failed in aes cipher");
  }

  const bool hashed = allocated
                      && check_(
                        1 == EVP_Digest(key, strlen(key), self->key, &len, EVP_sha256(), nullptr),
                        "cannot derive aes key from passphrase");

  const bool full_key = hashed && (sizeof(self->key) == len);

  if (!full_key) {
    free(self);
    self = nullptr;
  }

  *ctx = self;

  return full_key;
}

void aes_cipher_deinit(void *const ctx)
{
  if (nullptr != ctx) {
    OPENSSL_cleanse(ctx, sizeof(Aes_t));
    free(ctx);
  }
}

bool aes_cipher_encrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  const Aes_t *const self = ctx;

  size_t body_len = 0U;

  uint8_t *const iv   = out;
  uint8_t *const body = &out[k_iv_size];

  // clang-format off
  const bool ok = check_(1 == RAND_bytes(iv, k_iv_size),                         "cannot generate random aes iv")
                  && check_(run_(self, iv, 1, in, (int)in_len, body, &body_len), "cannot encrypt message with aes");
  // clang-format on

  *out_len = (size_t)k_iv_size + body_len;

  return ok;
}

bool aes_cipher_decrypt(
  const void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len)
{
  const Aes_t *const self = ctx;

  const uint8_t *const iv   = in;
  const uint8_t *const body = &in[k_iv_size];

  const bool has_body = (in_len > (size_t)k_iv_size);
  const int body_len  = has_body ? ((int)in_len - k_iv_size) : 0;

  const bool ok = has_body && run_(self, iv, 0, body, body_len, out, out_len);

  if (!ok) {
    ERR_clear_error();
  }

  return ok;
}

#include "_buffer.h"

#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

constexpr size_t k_aes256_key_size = 32;
constexpr size_t k_gcm_nonce_size  = 12;
constexpr size_t k_gcm_tag_size    = 16;

constexpr int k_pbkdf2_iterations = 600000;
constexpr char k_pbkdf2_salt[]    = "sysprog-telegram";

typedef struct Aes {
  uint8_t key[k_aes256_key_size];
  Buffer_t out;
} Aes_t;

static bool check_(const bool ok, const char *const what)
{
  if (!ok) {
    fprintf(stderr, "%s:\n", what);
    ERR_print_errors_fp(stderr);
  }

  return ok;
}

static bool derive_(const char *const passphrase, uint8_t *const key)
{
  const int passphrase_len = (int)strlen(passphrase);
  const int salt_len       = (int)strlen(k_pbkdf2_salt);

  const int ret = PKCS5_PBKDF2_HMAC(
    passphrase,
    passphrase_len,
    (const unsigned char *)k_pbkdf2_salt,
    salt_len,
    k_pbkdf2_iterations,
    EVP_sha256(),
    k_aes256_key_size,
    key);

  return 1 == ret;
}

static bool gcm_encrypt_(
  const Aes_t *const self,
  const uint8_t *const nonce,
  const uint8_t *const plaintext,
  const int plaintext_len,
  uint8_t *const ciphertext,
  uint8_t *const tag)
{
  EVP_CIPHER_CTX *const ctx = EVP_CIPHER_CTX_new();

  int update_len = 0;
  int final_len  = 0;

  const bool ok =
    (nullptr != ctx)
    && (1 == EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, self->key, nonce))
    && (1 == EVP_EncryptUpdate(ctx, ciphertext, &update_len, plaintext, plaintext_len))
    && (1 == EVP_EncryptFinal_ex(ctx, &ciphertext[update_len], &final_len))
    && (1 == EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, k_gcm_tag_size, tag));

  EVP_CIPHER_CTX_free(ctx);

  return ok;
}

static bool gcm_decrypt_(
  const Aes_t *const self,
  const uint8_t *const nonce,
  const uint8_t *const ciphertext,
  const int ciphertext_len,
  const uint8_t *const tag,
  uint8_t *const plaintext)
{
  EVP_CIPHER_CTX *const ctx = EVP_CIPHER_CTX_new();

  int update_len = 0;
  int final_len  = 0;

  const bool ok =
    (nullptr != ctx)
    && (1 == EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, self->key, nonce))
    && (1 == EVP_DecryptUpdate(ctx, plaintext, &update_len, ciphertext, ciphertext_len))
    && (1 == EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, k_gcm_tag_size, (void *)tag))
    && (1 == EVP_DecryptFinal_ex(ctx, &plaintext[update_len], &final_len));

  EVP_CIPHER_CTX_free(ctx);

  return ok;
}

bool aes_cipher_init(void **const ctx, const char *const key)
{
  Aes_t *self = malloc(sizeof(Aes_t));

  const bool allocated = (nullptr != self);

  if (allocated) {
    *self = (Aes_t){};
  } else {
    perror("memory allocation failed in aes cipher");
  }

  const bool derived =
    allocated && check_(derive_(key, self->key), "cannot derive aes key from passphrase");

  if (!derived) {
    free(self);
    self = nullptr;
  }

  *ctx = self;

  return derived;
}

void aes_cipher_deinit(void *const ctx)
{
  Aes_t *const self = ctx;

  if (nullptr != self) {
    buffer_release_(&self->out);
    OPENSSL_cleanse(self, sizeof(Aes_t));
  }

  free(self);
}

bool aes_cipher_encrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len)
{
  Aes_t *const self = ctx;

  const size_t frame_len = k_gcm_nonce_size + in_len + k_gcm_tag_size;

  bool ok = buffer_reserve_(&self->out, frame_len);

  if (ok) {
    uint8_t *const out_nonce      = &self->out.data[0U];
    uint8_t *const out_ciphertext = &self->out.data[k_gcm_nonce_size];
    uint8_t *const out_tag        = &self->out.data[k_gcm_nonce_size + in_len];

    // clang-format off
    ok = check_(1 == RAND_bytes(out_nonce, k_gcm_nonce_size),                               "cannot generate random aes nonce")
         && check_(gcm_encrypt_(self, out_nonce, in, (int)in_len, out_ciphertext, out_tag), "cannot encrypt message with aes");
    // clang-format on
  }

  *out     = ok ? self->out.data : nullptr;
  *out_len = ok ? frame_len : 0U;

  return ok;
}

bool aes_cipher_decrypt(
  void *const ctx,
  const uint8_t *const in,
  const size_t in_len,
  const uint8_t **const out,
  size_t *const out_len)
{
  Aes_t *const self = ctx;

  const size_t nonce_and_tag_len = k_gcm_nonce_size + k_gcm_tag_size;

  const bool has_ciphertext   = (in_len > nonce_and_tag_len);
  const size_t ciphertext_len = has_ciphertext ? (in_len - nonce_and_tag_len) : 0U;

  bool ok = has_ciphertext && buffer_reserve_(&self->out, ciphertext_len);

  if (ok) {
    const uint8_t *const in_nonce      = &in[0U];
    const uint8_t *const in_ciphertext = &in[k_gcm_nonce_size];
    const uint8_t *const in_tag        = &in[k_gcm_nonce_size + ciphertext_len];

    ok = gcm_decrypt_(self, in_nonce, in_ciphertext, (int)ciphertext_len, in_tag, self->out.data);
  }

  if (!ok) {
    ERR_clear_error();
  }

  *out     = ok ? self->out.data : nullptr;
  *out_len = ok ? ciphertext_len : 0U;

  return ok;
}

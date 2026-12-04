#pragma once

#include <stddef.h>
#include <stdint.h>

/* Max ciphertext growth over plaintext, bytes (AES: IV + padding) */
constexpr size_t k_cipher_overhead = 32U;

typedef enum CipherType
{
  CIPHER_TYPE_NOT_SET = 0,
  CIPHER_TYPE_XOR     = 1,
  CIPHER_TYPE_AES     = 2,
  CIPHER_TYPE_PLAIN   = 3,
} CipherType_t;

typedef struct Cipher Cipher_t;

/**
 * @brief Create cipher.
 *
 * @param[in] type  Cipher type.
 * @param[in] key   Passphrase, not empty for xor/aes, ignored for plain. Must outlive cipher.
 *
 * @return Cipher to be released with cipher_deinit().
 * @retval nullptr  Unknown type, no key for xor/aes or no memory.
 */
[[nodiscard]] Cipher_t *cipher_init(const CipherType_t type, const char *const key);

/**
 * @brief Release cipher.
 *
 * @param[in] self  Cipher or nullptr.
 */
void cipher_deinit(Cipher_t *const self);

/**
 * @brief Encrypt message.
 *
 * @param[in]  self     Cipher.
 * @param[in]  in       Plaintext.
 * @param[in]  in_len   Plaintext length.
 * @param[out] out      Buffer of at least in_len + k_cipher_overhead bytes.
 * @param[out] out_len  Ciphertext length.
 *
 * @return Encryption result.
 * @retval true   Message is encrypted.
 * @retval false  Encryption failed.
 */
bool cipher_encrypt(
  const Cipher_t *const self,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len);

/**
 * @brief Decrypt message.
 *
 * @param[in]  self     Cipher.
 * @param[in]  in       Ciphertext.
 * @param[in]  in_len   Ciphertext length.
 * @param[out] out      Buffer of at least in_len bytes.
 * @param[out] out_len  Plaintext length.
 *
 * @return Decryption result.
 * @retval true   Message is decrypted.
 * @retval false  Wrong key or broken message.
 */
bool cipher_decrypt(
  const Cipher_t *const self,
  const uint8_t *const in,
  const size_t in_len,
  uint8_t *const out,
  size_t *const out_len);

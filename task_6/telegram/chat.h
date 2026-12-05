#pragma once

#include "crypto/cipher.h"
#include "transport/transport.h"

typedef struct ChatConfig {
  TransportType_t transport_type;
  TransportConfig_t transport;
  CipherType_t cipher_type;
  const char *key;
} ChatConfig_t;

/**
 * @brief Run p2p chat between terminal and peer until one side leaves.
 *
 * @param[in] config  Transport, its ends, cipher and key.
 *
 * @return Exit status code from <sysexits.h>.
 * @retval EX_OK           Input ended (Ctrl-D) or peer left.
 * @retval EX_USAGE        No transport, no cipher or no key for xor/aes. Nothing opened.
 * @retval EX_SOFTWARE     Cipher setup failed with valid config (OpenSSL error).
 * @retval EX_UNAVAILABLE  Transport setup failed: pipe/fifo/socket/connect error.
 */
[[nodiscard]] int terminal_chat_run(const ChatConfig_t *const config);

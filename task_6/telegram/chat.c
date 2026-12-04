#include "chat.h"

#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>
#include <sysexits.h>
#include <unistd.h>

constexpr size_t k_message_max = k_transport_frame_max - k_cipher_overhead;

static bool send_(
  Transport_t *const transport,
  const Cipher_t *const cipher,
  const uint8_t *const message,
  const size_t len)
{
  uint8_t frame[k_transport_frame_max] = {};
  size_t frame_len                     = 0U;

  const bool encrypted = cipher_encrypt(cipher, message, len, frame, &frame_len);

  return encrypted && transport_send(transport, frame, frame_len);
}

static bool process_frame_(Transport_t *const transport, const Cipher_t *const cipher)
{
  uint8_t frame[k_transport_frame_max]   = {};
  uint8_t message[k_transport_frame_max] = {};
  size_t len                             = 0U;

  const ssize_t frame_len = transport_recv(transport, frame);

  const bool decrypted =
    (frame_len > 0) && cipher_decrypt(cipher, frame, (size_t)frame_len, message, &len);

  if (decrypted) {
    printf("< %.*s\n", (int)len, (const char *)message);
  } else if (frame_len > 0) {
    printf("< (%zd bytes that cannot be decrypted: wrong key?)\n", frame_len);
  } else {
    /* No actions otherwise */
  }

  const bool peer_gone = (frame_len < 0);

  if (peer_gone) {
    printf("* peer has left\n");
  }

  fflush(stdout);

  return !peer_gone;
}

static bool process_input_(Transport_t *const transport, const Cipher_t *const cipher, const int fd)
{
  uint8_t line[k_message_max] = {};

  const ssize_t n = read(fd, line, sizeof(line));

  const bool input_over    = (n <= 0);
  const size_t read_len    = input_over ? 0U : (size_t)n;
  const bool ends_with_eol = (read_len > 0U) && ('\n' == line[read_len - 1U]);
  const size_t message_len = ends_with_eol ? (read_len - 1U) : read_len;
  const bool empty_message = (0U == message_len);

  return !input_over && (empty_message || send_(transport, cipher, line, message_len));
}

static void loop_(Transport_t *const transport, const Cipher_t *const cipher)
{
  struct pollfd fds[] = {
    {.fd = transport_fd(transport), .events = POLLIN},
    {.fd = STDIN_FILENO, .events = POLLIN},
  };

  bool ok = true;

  while (ok) {
    constexpr int k_poll_wait_forever = -1;

    const bool ready         = (poll(fds, sizeof(fds) / sizeof(fds[0U]), k_poll_wait_forever) > 0);
    const bool frame_arrived = ready && (0 != fds[0U].revents);
    const bool input_arrived = ready && !frame_arrived;

    ok = (frame_arrived && process_frame_(transport, cipher))
         || (input_arrived && process_input_(transport, cipher, STDIN_FILENO));
  }
}

int terminal_chat_run(const ChatConfig_t *const config)
{
  signal(SIGPIPE, SIG_IGN);

  const bool transport_chosen = (TRANSPORT_TYPE_NOT_SET != config->transport_type);
  const bool cipher_chosen    = (CIPHER_TYPE_NOT_SET != config->cipher_type);
  const bool is_plain         = (CIPHER_TYPE_PLAIN == config->cipher_type);
  const bool key_given        = (nullptr != config->key) && ('\0' != *config->key);
  const bool config_ok        = transport_chosen && cipher_chosen && (is_plain || key_given);

  Cipher_t *const cipher = config_ok ? cipher_init(config->cipher_type, config->key) : nullptr;
  const bool cipher_ok   = (nullptr != cipher);

  Transport_t *const transport =
    cipher_ok ? transport_init(config->transport_type, &config->transport) : nullptr;
  const bool transport_ok = (nullptr != transport);

  if (transport_ok) {
    loop_(transport, cipher);
  }

  transport_deinit(transport);
  cipher_deinit(cipher);

  int ret = EX_SOFTWARE;

  if (!config_ok) {
    ret = EX_USAGE;
  } else if (!cipher_ok) {
    ret = EX_SOFTWARE;
  } else if (!transport_ok) {
    ret = EX_UNAVAILABLE;
  } else {
    ret = EX_OK;
  }

  return ret;
}

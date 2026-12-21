#include "options.h"

#include <getopt.h>

bool options_parse(const int argc, char *argv[], ChatConfig_t *const config)
{
  int transport_type = TRANSPORT_TYPE_NOT_SET;
  int cipher_type    = CIPHER_TYPE_NOT_SET;
  bool options_ok    = true;
  int opt            = 0;

  const struct option long_options[] = {
    {"pipe", no_argument, &transport_type, TRANSPORT_TYPE_PIPE},
    {"fifo", no_argument, &transport_type, TRANSPORT_TYPE_FIFO},
    {"tcp", no_argument, &transport_type, TRANSPORT_TYPE_TCP},
    {"udp", no_argument, &transport_type, TRANSPORT_TYPE_UDP},
    {"icmp", no_argument, &transport_type, TRANSPORT_TYPE_ICMP},
    {"xor", no_argument, &cipher_type, CIPHER_TYPE_XOR},
    {"aes", no_argument, &cipher_type, CIPHER_TYPE_AES},
    {"plain", no_argument, &cipher_type, CIPHER_TYPE_PLAIN},
    {"key", required_argument, nullptr, 'k'},
    {"local", required_argument, nullptr, 'l'},
    {"remote", required_argument, nullptr, 'r'},
    {"address", required_argument, nullptr, 'a'},
    {nullptr, 0, nullptr, 0},
  };

  *config = (ChatConfig_t){.transport = {.address = "127.0.0.1"}};

  while (-1 != (opt = getopt_long(argc, argv, "k:l:r:a:", long_options, nullptr))) {
    // clang-format off
    switch (opt) {
      case 0:   {                                        break; }
      case 'k': { config->key               = optarg;    break; }
      case 'l': { config->transport.local   = optarg;    break; }
      case 'r': { config->transport.remote  = optarg;    break; }
      case 'a': { config->transport.address = optarg;    break; }
      default:  { options_ok                = false;     break; }
    }
    // clang-format on
  }

  config->transport_type = (TransportType_t)transport_type;
  config->cipher_type    = (CipherType_t)cipher_type;

  const bool no_extra_args    = (optind == argc);
  const bool transport_chosen = (TRANSPORT_TYPE_NOT_SET != config->transport_type);
  const bool cipher_chosen    = (CIPHER_TYPE_NOT_SET != config->cipher_type);
  const bool is_plain         = (CIPHER_TYPE_PLAIN == config->cipher_type);
  const bool key_given        = (nullptr != config->key);
  const bool is_pipe          = (TRANSPORT_TYPE_PIPE == config->transport_type);
  const bool ends_given =
    (nullptr != config->transport.local) && (nullptr != config->transport.remote);

  return options_ok
         && no_extra_args
         && transport_chosen
         && cipher_chosen
         && (is_plain || key_given)
         && (is_pipe || ends_given);
}

#pragma once

#include "chat.h"

constexpr char k_tg_help_message[] =
  "Usage:\n"
  "    telegram <transport> <cipher> [-k <key>] [-l <local> -r <remote>] [-a <ipv4>]\n"
  "\n"
  "    transport:  --pipe | --fifo | --tcp | --udp | --icmp\n"
  "    cipher:     --plain | --xor | --aes (AES-256-GCM)\n"
  "    -k, --key       passphrase, the same for both peers, not needed for --plain\n"
  "    -l, --local     own end:  fifo file to read, tcp/udp port, icmp echo identifier\n"
  "    -r, --remote    peer end: fifo file to write, tcp/udp port, icmp echo identifier\n"
  "    -a, --address   IPv4 of the peer machine for tcp/udp/icmp, default: 127.0.0.1\n"
  "\n"
  "Examples, both peers are equal, start them in two terminals in any order.\n"
  "Network examples use two machines, 192.168.64.1 and 192.168.64.7;\n"
  "on one machine drop -a on both sides (default 127.0.0.1).\n"
  "\n"
  "    pipe, forked child echoes each message back, no second terminal:\n"
  "        ./telegram --pipe --aes -k secret\n"
  "\n"
  "    fifo, one machine only:\n"
  "        ./telegram --fifo --aes -k secret -l /tmp/a -r /tmp/b\n"
  "        ./telegram --fifo --aes -k secret -l /tmp/b -r /tmp/a\n"
  "\n"
  "    tcp:\n"
  "        on 192.168.64.1:  ./telegram --tcp --xor -k secret -l 5001 -r 5002 -a 192.168.64.7\n"
  "        on 192.168.64.7:  ./telegram --tcp --xor -k secret -l 5002 -r 5001 -a 192.168.64.1\n"
  "\n"
  "    udp without encryption:\n"
  "        on 192.168.64.1:  ./telegram --udp --plain -l 5001 -r 5002 -a 192.168.64.7\n"
  "        on 192.168.64.7:  ./telegram --udp --plain -l 5002 -r 5001 -a 192.168.64.1\n"
  "\n"
  "    icmp, raw socket needs root:\n"
  "        on 192.168.64.1:  sudo ./telegram --icmp --aes -k secret -l 1 -r 2 -a 192.168.64.7\n"
  "        on 192.168.64.7:  sudo ./telegram --icmp --aes -k secret -l 2 -r 1 -a 192.168.64.1\n";

/**
 * @brief Fill config from command line.
 *
 * @param[in]  argc    Argument count from main().
 * @param[in]  argv    Arguments from main().
 * @param[out] config  Parsed config.
 *
 * @return Config validity.
 * @retval true   Config is valid.
 * @retval false  Config is invalid.
 */
[[nodiscard]] bool options_parse(const int argc, char *argv[], ChatConfig_t *const config);

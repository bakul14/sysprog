#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>

/**
 * @brief Parse IPv4 address, print error if it is invalid.
 *
 * @param[in]  address  Address string, e.g. "127.0.0.1".
 * @param[out] out      Parsed address.
 *
 * @return Address validity.
 * @retval true   Address is valid.
 * @retval false  Address is invalid, error is printed.
 */
static inline bool ipv4_(const char *const address, struct in_addr *const out)
{
  const bool ok = (1 == inet_pton(AF_INET, address, out));

  if (!ok) {
    fprintf(stderr, "invalid peer IPv4 address: %s\n", address);
  }

  return ok;
}

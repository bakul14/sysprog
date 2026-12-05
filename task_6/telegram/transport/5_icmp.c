#define _DEFAULT_SOURCE /* glibc: struct ip, struct icmp, ICMP_MINLEN with '-std=c23' flag */

#include "_inet.h"
#include "_utils.h"
#include "transport.h"

#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

constexpr size_t k_icmp_payload_max = IP_MAXPACKET - sizeof(struct ip) - ICMP_MINLEN;

typedef struct Icmp {
  int fd;
  struct sockaddr_in peer;
  uint16_t own_id;
  uint16_t peer_id;
  uint16_t sequence;
  alignas(struct icmp) uint8_t tx_packet[ICMP_MINLEN + k_icmp_payload_max];
  alignas(struct ip) uint8_t rx_packet[IP_MAXPACKET];
} Icmp_t;

static uint16_t checksum_(const uint8_t *const data, const size_t len)
{
  uint32_t sum = 0U;

  for (size_t i = 0U; i < len; i += 2U) {
    const bool has_low  = ((i + 1U) < len);
    const uint32_t high = (uint32_t)data[i] << 8U;
    const uint32_t low  = has_low ? data[i + 1U] : 0U;

    sum += high | low;
  }

  while (sum > UINT16_MAX) {
    sum = (sum & UINT16_MAX) + (sum >> 16U);
  }

  return htons((uint16_t)~sum);
}

void icmp_transport_deinit(void *const ctx)
{
  Icmp_t *const self = ctx;

  close(self->fd);
  free(self);
}

void *icmp_transport_init(const TransportConfig_t *const config)
{
  Icmp_t *self = malloc(sizeof(Icmp_t));

  const bool allocated = check_(nullptr != self, "memory allocation failed in icmp transport");

  if (allocated) {
    self->fd       = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    self->peer     = (struct sockaddr_in){.sin_family = AF_INET};
    self->own_id   = (uint16_t)strtoul(config->local, nullptr, 10);
    self->peer_id  = (uint16_t)strtoul(config->remote, nullptr, 10);
    self->sequence = 0U;
  }

  const bool ok = allocated
                  && ipv4_(config->address, &self->peer.sin_addr)
                  && check_(self->fd >= 0, "cannot create raw icmp socket (needs root)");

  if (allocated && !ok) {
    icmp_transport_deinit(self);
    self = nullptr;
  }

  return self;
}

bool icmp_transport_send(void *const ctx, const uint8_t *const data, const size_t len)
{
  Icmp_t *const self = ctx;

  const bool fits = (len <= k_icmp_payload_max);

  if (!fits) {
    fprintf(
      stderr,
      "cannot send icmp message of %zu bytes: icmp limit is %zu bytes\n",
      len,
      k_icmp_payload_max);
  }

  struct icmp *const icmp = (struct icmp *)self->tx_packet;

  if (fits) {
    *icmp = (struct icmp){
      .icmp_type = ICMP_ECHOREPLY,
      .icmp_id   = htons(self->own_id),
      .icmp_seq  = htons(++self->sequence),
    };
    memcpy(&self->tx_packet[ICMP_MINLEN], data, len);
    icmp->icmp_cksum = checksum_(self->tx_packet, ICMP_MINLEN + len);
  }

  const ssize_t sent = fits ? sendto(
                                self->fd,
                                self->tx_packet,
                                ICMP_MINLEN + len,
                                0,
                                (const struct sockaddr *)&self->peer,
                                sizeof(self->peer))
                            : -1;

  return sent >= 0;
}

ssize_t icmp_transport_recv(void *const ctx, const uint8_t **const data)
{
  Icmp_t *const self = ctx;

  const ssize_t n = recv(self->fd, self->rx_packet, sizeof(self->rx_packet), 0);

  const size_t ip_len           = 4U * ((const struct ip *)self->rx_packet)->ip_hl;
  const size_t headers_len      = ip_len + ICMP_MINLEN;
  const struct icmp *const icmp = (const struct icmp *)&self->rx_packet[ip_len];

  const bool socket_failed = (n < 0);
  const bool has_headers   = (n >= (ssize_t)headers_len);
  const bool is_echo_reply = has_headers && (ICMP_ECHOREPLY == icmp->icmp_type);
  const bool from_peer     = has_headers && (self->peer_id == ntohs(icmp->icmp_id));
  const bool ours          = is_echo_reply && from_peer;

  *data = ours ? &self->rx_packet[headers_len] : nullptr;

  const ssize_t len = ours ? (n - (ssize_t)headers_len) : 0;

  return socket_failed ? -1 : len;
}

int icmp_transport_fd(const void *const ctx)
{
  const Icmp_t *const self = ctx;

  return self->fd;
}

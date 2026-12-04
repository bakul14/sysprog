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
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct Icmp {
  int fd;
  struct sockaddr_in peer;
  uint16_t own_id;
  uint16_t peer_id;
  uint16_t sequence;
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
    *self = (Icmp_t){
      .fd      = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP),
      .peer    = {.sin_family = AF_INET},
      .own_id  = (uint16_t)strtoul(config->local, nullptr, 10),
      .peer_id = (uint16_t)strtoul(config->remote, nullptr, 10),
    };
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

  alignas(struct icmp) uint8_t packet[ICMP_MINLEN + k_transport_frame_max] = {};

  struct icmp *const icmp = (struct icmp *)packet;

  icmp->icmp_type = ICMP_ECHOREPLY;
  icmp->icmp_id   = htons(self->own_id);
  icmp->icmp_seq  = htons(++self->sequence);
  memcpy(&packet[ICMP_MINLEN], data, len);
  icmp->icmp_cksum = checksum_(packet, ICMP_MINLEN + len);

  const ssize_t sent = sendto(
    self->fd,
    packet,
    ICMP_MINLEN + len,
    0,
    (const struct sockaddr *)&self->peer,
    sizeof(self->peer));

  return sent >= 0;
}

ssize_t icmp_transport_recv(void *const ctx, uint8_t *const data)
{
  const Icmp_t *const self = ctx;

  alignas(struct ip) uint8_t packet[sizeof(struct ip) + ICMP_MINLEN + k_transport_frame_max] = {};

  const ssize_t n = recv(self->fd, packet, sizeof(packet), 0);

  const size_t ip_len           = 4U * ((const struct ip *)packet)->ip_hl;
  const size_t headers_len      = ip_len + ICMP_MINLEN;
  const struct icmp *const icmp = (const struct icmp *)&packet[ip_len];

  const bool socket_failed = (n < 0);
  const bool has_headers   = (n >= (ssize_t)headers_len);
  const bool is_echo_reply = has_headers && (ICMP_ECHOREPLY == icmp->icmp_type);
  const bool from_peer     = has_headers && (self->peer_id == ntohs(icmp->icmp_id));
  const bool ours          = is_echo_reply && from_peer;

  const ssize_t len = ours ? (n - (ssize_t)headers_len) : 0;

  if (ours) {
    memcpy(data, &packet[headers_len], (size_t)len);
  }

  return socket_failed ? -1 : len;
}

int icmp_transport_fd(const void *const ctx)
{
  const Icmp_t *const self = ctx;

  return self->fd;
}

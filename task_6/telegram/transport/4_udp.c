#define _DEFAULT_SOURCE /* glibc: struct ip, struct udphdr, IP_MAXPACKET with '-std=c23' flag */

#include "_inet.h"
#include "_utils.h"
#include "transport.h"

#include <errno.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

constexpr size_t k_udp_payload_max = IP_MAXPACKET - sizeof(struct ip) - sizeof(struct udphdr);

typedef struct Udp {
  int fd;
  uint8_t datagram[k_udp_payload_max];
} Udp_t;

void udp_transport_deinit(void *const ctx)
{
  Udp_t *const self = ctx;

  close(self->fd);
  free(self);
}

void *udp_transport_init(const TransportConfig_t *const config)
{
  const struct sockaddr_in own = {
    .sin_family = AF_INET,
    .sin_port   = htons((uint16_t)strtoul(config->local, nullptr, 10)),
    .sin_addr   = {.s_addr = htonl(INADDR_ANY)},
  };

  struct sockaddr_in peer = {
    .sin_family = AF_INET,
    .sin_port   = htons((uint16_t)strtoul(config->remote, nullptr, 10)),
  };

  Udp_t *self = malloc(sizeof(Udp_t));

  const bool allocated = check_(nullptr != self, "memory allocation failed in udp transport");

  if (allocated) {
    self->fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  }

  // clang-format off
  const bool ok = allocated
                  && ipv4_(config->address, &peer.sin_addr)
                  && check_(self->fd >= 0,                                                   "cannot create udp socket")
                  && check_(0 == bind(self->fd, (const struct sockaddr *)&own, sizeof(own)), "cannot bind udp socket to own port")
                  && check_(0 == connect(self->fd, (struct sockaddr *)&peer, sizeof(peer)),  "cannot set udp peer address");
  // clang-format on

  if (allocated && !ok) {
    udp_transport_deinit(self);
    self = nullptr;
  }

  return self;
}

bool udp_transport_send(void *const ctx, const uint8_t *const data, const size_t len)
{
  const Udp_t *const self = ctx;

  const bool sent = (send(self->fd, data, len, 0) >= 0);

  const bool peer_not_up_yet = !sent && (ECONNREFUSED == errno);

  return check_(sent || peer_not_up_yet, "cannot send udp datagram to peer");
}

ssize_t udp_transport_recv(void *const ctx, const uint8_t **const data)
{
  Udp_t *const self = ctx;

  *data = self->datagram;

  const ssize_t n = recv(self->fd, self->datagram, sizeof(self->datagram), 0);

  const bool peer_not_up_yet = (n < 0) && (ECONNREFUSED == errno);

  return peer_not_up_yet ? 0 : n;
}

int udp_transport_fd(const void *const ctx)
{
  const Udp_t *const self = ctx;

  return self->fd;
}

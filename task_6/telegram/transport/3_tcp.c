#include "_inet.h"
#include "_stream.h"
#include "_utils.h"
#include "transport.h"

#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct Tcp {
  int fd;
  uint8_t frame[k_stream_frame_max];
} Tcp_t;

static int wait_for_peer_(const uint16_t port)
{
  const struct sockaddr_in addr = {
    .sin_family = AF_INET,
    .sin_port   = htons(port),
    .sin_addr   = {.s_addr = htonl(INADDR_ANY)},
  };

  const int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

  const int on = 1;

  constexpr int k_pending_peers_max = 1;

  // clang-format off
  const bool listening = check_(listener >= 0,                                                           "cannot create tcp listening socket")
                         && check_(0 == setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)), "cannot allow reuse of tcp listening port")
                         && check_(0 == bind(listener, (const struct sockaddr *)&addr, sizeof(addr)),    "cannot bind tcp listening socket to own port")
                         && check_(0 == listen(listener, k_pending_peers_max),                           "cannot listen for tcp peer");
  // clang-format on

  const int fd = listening ? accept(listener, nullptr, nullptr) : -1;

  const bool accepted = listening && check_(fd >= 0, "cannot accept tcp connection from peer");

  close(listener);

  return accepted ? fd : -1;
}

void tcp_transport_deinit(void *const ctx)
{
  Tcp_t *const self = ctx;

  close(self->fd);
  free(self);
}

void *tcp_transport_init(const TransportConfig_t *const config)
{
  struct sockaddr_in peer = {
    .sin_family = AF_INET,
    .sin_port   = htons((uint16_t)strtoul(config->remote, nullptr, 10)),
  };

  Tcp_t *self = malloc(sizeof(Tcp_t));

  int fd = -1;

  // clang-format off
  const bool socket_ok = check_(nullptr != self, "memory allocation failed in tcp transport")
                         && ipv4_(config->address, &peer.sin_addr)
                         && check_((fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) >= 0, "cannot create tcp socket");
  // clang-format on

  const bool peer_listening =
    socket_ok && (0 == connect(fd, (struct sockaddr *)&peer, sizeof(peer)));

  if (socket_ok && !peer_listening) {
    close(fd);
    fd = wait_for_peer_((uint16_t)strtoul(config->local, nullptr, 10));
  }

  const bool ok = (fd >= 0);

  if (ok) {
    self->fd = fd;
  } else {
    free(self);
    self = nullptr;
  }

  return self;
}

bool tcp_transport_send(void *const ctx, const uint8_t *const data, const size_t len)
{
  const Tcp_t *const self = ctx;

  return stream_send_(self->fd, data, len);
}

ssize_t tcp_transport_recv(void *const ctx, const uint8_t **const data)
{
  Tcp_t *const self = ctx;

  *data = self->frame;

  return stream_recv_(self->fd, self->frame);
}

int tcp_transport_fd(const void *const ctx)
{
  const Tcp_t *const self = ctx;

  return self->fd;
}

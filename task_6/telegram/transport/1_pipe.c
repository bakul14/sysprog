#include "_stream.h"
#include "_utils.h"
#include "transport.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct Pipe {
  int rx_fd;
  int tx_fd;
  pid_t child;
  uint8_t frame[k_stream_frame_max];
} Pipe_t;

static void echo_(Pipe_t *const self)
{
  bool ok = true;

  while (ok) {
    const ssize_t len = stream_recv_(self->rx_fd, self->frame);

    ok = (len >= 0) && stream_send_(self->tx_fd, self->frame, (size_t)len);
  }
}

void pipe_transport_deinit(void *const ctx)
{
  Pipe_t *const self = ctx;

  const bool is_parent = (self->child > 0);

  close(self->tx_fd);
  close(self->rx_fd);

  if (is_parent) {
    waitpid(self->child, nullptr, 0);
  }

  free(self);
}

void *pipe_transport_init(const TransportConfig_t *const config)
{
  (void)config;

  Pipe_t *self = malloc(sizeof(Pipe_t));

  int downlink[2] = {-1, -1};
  int uplink[2]   = {-1, -1};

  // clang-format off
  const bool ok = check_(nullptr != self,                "memory allocation failed in pipe transport")
                  && check_(0 == pipe(downlink),         "cannot create pipe from parent to child")
                  && check_(0 == pipe(uplink),           "cannot create pipe from child to parent")
                  && check_((self->child = fork()) >= 0, "cannot fork echo child for pipe transport");
  // clang-format on

  const bool parent = ok && (self->child > 0);
  const bool child  = ok && (0 == self->child);

  if (ok) {
    self->rx_fd = parent ? uplink[0] : downlink[0];
    self->tx_fd = parent ? downlink[1] : uplink[1];

    close(parent ? uplink[1] : downlink[1]);
    close(parent ? downlink[0] : uplink[0]);

  } else {
    close(downlink[0]);
    close(downlink[1]);
    close(uplink[0]);
    close(uplink[1]);
    free(self);
    self = nullptr;
  }

  if (child) {
    echo_(self);
    pipe_transport_deinit(self);
    _exit(EXIT_SUCCESS);
  }

  return self;
}

bool pipe_transport_send(void *const ctx, const uint8_t *const data, const size_t len)
{
  const Pipe_t *const self = ctx;

  return stream_send_(self->tx_fd, data, len);
}

ssize_t pipe_transport_recv(void *const ctx, const uint8_t **const data)
{
  Pipe_t *const self = ctx;

  *data = self->frame;

  return stream_recv_(self->rx_fd, self->frame);
}

int pipe_transport_fd(const void *const ctx)
{
  const Pipe_t *const self = ctx;

  return self->rx_fd;
}

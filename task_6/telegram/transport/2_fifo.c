#include "_stream.h"
#include "_utils.h"
#include "transport.h"

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct Fifo {
  int rx_fd;
  int tx_fd;
  const char *path;
  uint8_t frame[k_stream_frame_max];
} Fifo_t;

static bool make_(const char *const path)
{
  const bool made = (0 == mkfifo(path, 0600)) || (EEXIST == errno);

  if (!made) {
    fprintf(stderr, "cannot create fifo %s: %s\n", path, strerror(errno));
  }

  return made;
}

static int open_(const char *const path, const int flags, const char *const purpose)
{
  const int fd = open(path, flags);

  if (fd < 0) {
    fprintf(stderr, "cannot open fifo %s for %s: %s\n", path, purpose, strerror(errno));
  }

  return fd;
}

void fifo_transport_deinit(void *const ctx)
{
  Fifo_t *const self = ctx;

  close(self->tx_fd);
  close(self->rx_fd);
  unlink(self->path);
  free(self);
}

void *fifo_transport_init(const TransportConfig_t *const config)
{
  Fifo_t *self = malloc(sizeof(Fifo_t));

  const bool allocated  = check_(nullptr != self, "memory allocation failed in fifo transport");
  const bool read_first = (strcmp(config->local, config->remote) < 0);

  if (allocated) {
    self->rx_fd = -1;
    self->tx_fd = -1;
    self->path  = config->local;
  }

  const bool made = allocated && make_(config->local) && make_(config->remote);

  bool ok = made;

  if (made && read_first) {
    ok = ((self->rx_fd = open_(config->local, O_RDONLY, "reading")) >= 0)
         && ((self->tx_fd = open_(config->remote, O_WRONLY, "writing")) >= 0);
  } else if (made) {
    ok = ((self->tx_fd = open_(config->remote, O_WRONLY, "writing")) >= 0)
         && ((self->rx_fd = open_(config->local, O_RDONLY, "reading")) >= 0);
  } else {
    /* No actions otherwise */
  }

  if (allocated && !ok) {
    fifo_transport_deinit(self);
    self = nullptr;
  }

  return self;
}

bool fifo_transport_send(void *const ctx, const uint8_t *const data, const size_t len)
{
  const Fifo_t *const self = ctx;

  return stream_send_(self->tx_fd, data, len);
}

ssize_t fifo_transport_recv(void *const ctx, const uint8_t **const data)
{
  Fifo_t *const self = ctx;

  *data = self->frame;

  return stream_recv_(self->rx_fd, self->frame);
}

int fifo_transport_fd(const void *const ctx)
{
  const Fifo_t *const self = ctx;

  return self->rx_fd;
}

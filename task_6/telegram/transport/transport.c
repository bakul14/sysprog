#include "transport.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

void *pipe_transport_init(const TransportConfig_t *const config);
void *fifo_transport_init(const TransportConfig_t *const config);
void *tcp_transport_init(const TransportConfig_t *const config);
void *udp_transport_init(const TransportConfig_t *const config);
void *icmp_transport_init(const TransportConfig_t *const config);

void pipe_transport_deinit(void *const ctx);
void fifo_transport_deinit(void *const ctx);
void tcp_transport_deinit(void *const ctx);
void udp_transport_deinit(void *const ctx);
void icmp_transport_deinit(void *const ctx);

bool pipe_transport_send(void *const ctx, const uint8_t *const data, const size_t len);
bool fifo_transport_send(void *const ctx, const uint8_t *const data, const size_t len);
bool tcp_transport_send(void *const ctx, const uint8_t *const data, const size_t len);
bool udp_transport_send(void *const ctx, const uint8_t *const data, const size_t len);
bool icmp_transport_send(void *const ctx, const uint8_t *const data, const size_t len);

ssize_t pipe_transport_recv(void *const ctx, const uint8_t **const data);
ssize_t fifo_transport_recv(void *const ctx, const uint8_t **const data);
ssize_t tcp_transport_recv(void *const ctx, const uint8_t **const data);
ssize_t udp_transport_recv(void *const ctx, const uint8_t **const data);
ssize_t icmp_transport_recv(void *const ctx, const uint8_t **const data);

int pipe_transport_fd(const void *const ctx);
int fifo_transport_fd(const void *const ctx);
int tcp_transport_fd(const void *const ctx);
int udp_transport_fd(const void *const ctx);
int icmp_transport_fd(const void *const ctx);

struct Transport {
  void *ctx;
  void (*deinit)(void *const ctx);
  bool (*send)(void *const ctx, const uint8_t *const data, const size_t len);
  ssize_t (*recv)(void *const ctx, const uint8_t **const data);
  int (*fd)(const void *const ctx);
};

Transport_t *transport_init(const TransportType_t type, const TransportConfig_t *const config)
{
  Transport_t *self = malloc(sizeof(Transport_t));

  const bool allocated = (nullptr != self);

  if (!allocated) {
    perror("memory allocation failed in transport");
  }

  if (allocated) {
    switch (type) {
      case TRANSPORT_TYPE_PIPE: {
        *self = (Transport_t){
          .ctx    = pipe_transport_init(config),
          .deinit = pipe_transport_deinit,
          .send   = pipe_transport_send,
          .recv   = pipe_transport_recv,
          .fd     = pipe_transport_fd,
        };
        break;
      }
      case TRANSPORT_TYPE_FIFO: {
        *self = (Transport_t){
          .ctx    = fifo_transport_init(config),
          .deinit = fifo_transport_deinit,
          .send   = fifo_transport_send,
          .recv   = fifo_transport_recv,
          .fd     = fifo_transport_fd,
        };
        break;
      }
      case TRANSPORT_TYPE_TCP: {
        *self = (Transport_t){
          .ctx    = tcp_transport_init(config),
          .deinit = tcp_transport_deinit,
          .send   = tcp_transport_send,
          .recv   = tcp_transport_recv,
          .fd     = tcp_transport_fd,
        };
        break;
      }
      case TRANSPORT_TYPE_UDP: {
        *self = (Transport_t){
          .ctx    = udp_transport_init(config),
          .deinit = udp_transport_deinit,
          .send   = udp_transport_send,
          .recv   = udp_transport_recv,
          .fd     = udp_transport_fd,
        };
        break;
      }
      case TRANSPORT_TYPE_ICMP: {
        *self = (Transport_t){
          .ctx    = icmp_transport_init(config),
          .deinit = icmp_transport_deinit,
          .send   = icmp_transport_send,
          .recv   = icmp_transport_recv,
          .fd     = icmp_transport_fd,
        };
        break;
      }
      default: {
        *self = (Transport_t){};
        break;
      }
    }
  }

  const bool ok = allocated && (nullptr != self->ctx);

  if (!ok) {
    free(self);
    self = nullptr;
  }

  return self;
}

void transport_deinit(Transport_t *const self)
{
  if (nullptr != self) {
    self->deinit(self->ctx);
  }

  free(self);
}

bool transport_send(const Transport_t *const self, const uint8_t *const data, const size_t len)
{
  return self->send(self->ctx, data, len);
}

ssize_t transport_recv(const Transport_t *const self, const uint8_t **const data)
{
  return self->recv(self->ctx, data);
}

int transport_fd(const Transport_t *const self)
{
  return self->fd(self->ctx);
}

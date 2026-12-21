#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

typedef enum TransportType
{
  TRANSPORT_TYPE_NOT_SET = 0,
  TRANSPORT_TYPE_PIPE    = 1,
  TRANSPORT_TYPE_FIFO    = 2,
  TRANSPORT_TYPE_TCP     = 3,
  TRANSPORT_TYPE_UDP     = 4,
  TRANSPORT_TYPE_ICMP    = 5,
} TransportType_t;

/* Peers are equal: each names its own end and the end of the other peer */
typedef struct TransportConfig {
  const char *address; /* peer IPv4 */
  const char *local;   /* fifo: file to read, tcp/udp: own port, icmp: own echo identifier */
  const char *remote;  /* fifo: file to write, tcp/udp: peer port, icmp: peer echo identifier */
} TransportConfig_t;

typedef struct Transport Transport_t;

/**
 * @brief Open transport to peer.
 *
 * @param[in] type    Transport type.
 * @param[in] config  Own and peer ends.
 *
 * @return Transport to be released with transport_deinit().
 * @retval nullptr  Unknown type or transport could not be opened.
 */
[[nodiscard]] Transport_t *transport_init(
  const TransportType_t type, const TransportConfig_t *const config);

/**
 * @brief Close transport and release it.
 *
 * @param[in] self  Transport or nullptr.
 */
void transport_deinit(Transport_t *const self);

/**
 * @brief Send one frame to peer.
 *
 * @param[in] self  Transport.
 * @param[in] data  Frame.
 * @param[in] len   Frame length.
 *
 * @return Send result.
 * @retval true   Frame is sent.
 * @retval false  Send failed or peer is gone.
 */
bool transport_send(const Transport_t *const self, const uint8_t *const data, const size_t len);

/**
 * @brief Receive one frame from peer.
 *
 * @param[in]  self  Transport.
 * @param[out] data  Frame in transport buffer, valid until next receive.
 *
 * @return Frame length.
 * @retval 0   Message is not for us.
 * @retval -1  Peer is gone.
 */
ssize_t transport_recv(const Transport_t *const self, const uint8_t **const data);

/**
 * @brief Descriptor to wait on with poll() before transport_recv().
 *
 * @param[in] self  Transport.
 *
 * @return File descriptor.
 */
int transport_fd(const Transport_t *const self);

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>

constexpr size_t k_stream_frame_max = UINT16_MAX;

/**
 * @brief Write frame to byte stream: be16 length || payload.
 *
 * @param[in] fd    Stream descriptor.
 * @param[in] data  Payload.
 * @param[in] len   Payload length.
 *
 * @return Write result.
 * @retval true   Whole frame is written.
 * @retval false  Payload is longer than k_stream_frame_max, write failed or stream is closed.
 */
static inline bool stream_send_(const int fd, const uint8_t *const data, const size_t len)
{
  const bool fits = (len <= k_stream_frame_max);

  if (!fits) {
    fprintf(
      stderr,
      "cannot send frame of %zu bytes: stream limit is %zu bytes\n",
      len,
      k_stream_frame_max);
  }

  const uint8_t len_high = (uint8_t)(len >> 8U);
  const uint8_t len_low  = (uint8_t)len;

  uint8_t prefix[2U] = {len_high, len_low};

  const struct iovec parts[] = {
    {.iov_base = &prefix[0U], .iov_len = sizeof(prefix)},
    {.iov_base = (void *)data, .iov_len = len},
  };

  const ssize_t written = fits ? writev(fd, parts, sizeof(parts) / sizeof(parts[0U])) : -1;

  return written == (ssize_t)(sizeof(prefix) + len);
}

/**
 * @brief Read exactly len bytes from byte stream.
 *
 * @param[in]  fd    Stream descriptor.
 * @param[out] data  Buffer of len bytes.
 * @param[in]  len   Bytes to read.
 *
 * @return Read result.
 * @retval true   All len bytes are read.
 * @retval false  EOF or read error.
 */
static inline bool read_all_(const int fd, uint8_t *const data, const size_t len)
{
  bool ok     = true;
  size_t done = 0U;

  while (ok && (done < len)) {
    const ssize_t n = read(fd, &data[done], len - done);

    ok = (n > 0);
    done += ok ? (size_t)n : 0U;
  }

  return ok;
}

/**
 * @brief Read frame from byte stream: be16 length || payload.
 *
 * @param[in]  fd    Stream descriptor.
 * @param[out] data  Buffer of k_stream_frame_max bytes.
 *
 * @return Payload length.
 * @retval -1  Stream is closed.
 */
static inline ssize_t stream_recv_(const int fd, uint8_t *const data)
{
  uint8_t prefix[2U] = {};

  const bool prefix_ok = read_all_(fd, prefix, sizeof(prefix));

  const size_t len   = ((size_t)prefix[0U] << 8U) | prefix[1U];
  const bool body_ok = prefix_ok && read_all_(fd, data, len);

  return body_ok ? (ssize_t)len : -1;
}

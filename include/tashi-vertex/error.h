#ifndef TASHI_VERTEX_ERROR_H
#define TASHI_VERTEX_ERROR_H

typedef enum {
  TV_OK = 0,

  /** @brief An argument provided to a function was invalid. */
  TV_ERROR_ARGUMENT = -1,

  /** @brief A required argument provided to a function was NULL. */
  TV_ERROR_ARGUMENT_NULL = -2,

  /** @brief Failed to parse a key from DER format. */
  TV_ERROR_KEY_FROM_DER = -3,

  /** @brief Failed to initialize a new TVContext. */
  TV_ERROR_CONTEXT = -4,

  /** @brief A provided buffer was too small to hold the required data. */
  TV_ERROR_BUFFER_TOO_SMALL = -5,

  /** @brief Failed to decode a Base58 string. */
  TV_ERROR_BASE58_DECODE = -6,

  /** @brief Failed to bind a socket. */
  TV_ERROR_SOCKET_BIND = -7,

  /** @brief Failed to start the engine. */
  TV_ERROR_ENGINE_START = -8,

  /** @brief General failure to receive a message. Likely the stream has been closed. */
  TV_ERROR_MESSAGE_RECEIVE = -9,

  /** @brief Attempt to send a transaction on a shutdown engine. */
  TV_ERROR_TRANSACTION_SEND_CLOSED = -10,

  /** @brief The transaction data exceeds the maximum allowed size (512 MiB). */
  TV_ERROR_TRANSACTION_DATA_TOO_LARGE = -11,

  /** @brief Failed to sign a message with the node's secret key. */
  TV_ERROR_SIGN = -12,
} TVResult;

#endif  // TASHI_VERTEX_ERROR_H

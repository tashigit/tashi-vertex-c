#ifndef TASHI_VERTEX_FAST_LANE_H
#define TASHI_VERTEX_FAST_LANE_H

#include <stddef.h>
#include <stdint.h>
#include <tashi-vertex/context.h>
#include <tashi-vertex/error.h>
#include <tashi-vertex/key-public.h>
#include <tashi-vertex/key-secret.h>
#include <tashi-vertex/peer.h>

/**
 * @brief The largest payload one fast lane message carries, in bytes.
 */
#define TV_FAST_LANE_MAX_PAYLOAD 1200

/**
 * @brief Opaque handle to a fast lane.
 *
 * The fast lane carries status that only needs its newest value, such as position or liveness,
 * outside consensus. Each message is signed with the node's Vertex secret key and sent as one UDP
 * datagram to every other node in the address book. A receiver checks the signature against the
 * sender's public key in the address book and keeps only the newest message from each sender.
 * Messages are not retransmitted, stored or ordered between senders.
 *
 * Each node's lane listens on its own port from the address book plus a fixed offset, and sends
 * to every other node's address with the same offset added. Every node must use the same offset.
 *
 * @see tv_free() to release the lane. Free it before its context.
 */
typedef struct TVFastLane TVFastLane;

/**
 * @brief Called once with the next status message from another node.
 *
 * @param result TV_OK, or TV_ERROR_MESSAGE_RECEIVE if the lane was freed while waiting.
 * @param sender The sender's public key, as listed in the address book.
 * @param seq The sender's sequence number; a higher number is newer.
 * @param sent_ms When the sender sent the message, in milliseconds since the Unix epoch, by the
 *                sender's clock.
 * @param data The payload.
 * @param len The payload length in bytes.
 *
 * The pointers are valid only during the callback; copy what is needed.
 */
typedef void (*TVFastLaneRecvCallback)(TVResult result, const TVKeyPublic* sender, uint64_t seq,
                                       uint64_t sent_ms, const uint8_t* data, size_t len,
                                       void* user_data);

/**
 * @brief Starts a fast lane for this node.
 *
 * @param context The context the lane runs on.
 * @param secret This node's Vertex secret key, used to sign every message.
 * @param peers The address book the engine is started with. It must contain this node. It is
 *              only read, so it can still be passed to tv_engine_start() afterwards.
 * @param port_offset Added to each node's port to get its fast lane port, for example 1000.
 *                    Must not be 0.
 * @param lane Receives the new lane.
 *
 * The lane listens on every local address of this node's address family.
 */
extern TVResult tv_fast_lane_start(const TVContext* context, const TVKeySecret* secret,
                                   const TVPeers* peers, uint16_t port_offset, TVFastLane** lane);

/**
 * @brief Signs a status message and sends it to every other node.
 *
 * At most TV_FAST_LANE_MAX_PAYLOAD bytes. Delivery is not confirmed; a message that is lost is
 * replaced by the next one.
 */
extern TVResult tv_fast_lane_send(const TVFastLane* lane, const uint8_t* data, size_t len);

/**
 * @brief Waits for the next status message from another node.
 *
 * The callback is invoked once. Call again for every message to be received.
 */
extern TVResult tv_fast_lane_recv(const TVFastLane* lane, TVFastLaneRecvCallback callback,
                                  void* user_data);

#endif  // TASHI_VERTEX_FAST_LANE_H

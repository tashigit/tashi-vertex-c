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
 * Received messages wait in the lane until the application takes them, one per sender: a newer
 * message from a sender replaces the one waiting from it. Memory is bounded by the number of nodes.
 *
 * Each node's lane listens on its own port from the address book plus a fixed offset, and sends
 * to every other node's address with the same offset added. Every node must use the same offset.
 *
 * The address book is read once, by tv_fast_lane_start(). Nodes that join the session later are
 * not sent to, and their messages are dropped. To include them, free the lane and start a new one
 * with the new address book.
 *
 * Restarts and replays: each tv_fast_lane_start() picks a random boot id, and the sequence number
 * counts up from 1 within it. Neither uses the clock, so when a node's clock steps back, for
 * example after a power loss with no time source, nothing changes for the lane. After a restart,
 * the new boot is heard once the previous boot has been quiet for 3 seconds, by the receiver's
 * monotonic clock. Replayed messages from old boots are rejected while the sender is live, that is
 * while it sends at least once every 3 seconds, so send more often than that. A node whose lane
 * has just started accepts the first valid message from each sender, which can be a recorded one,
 * and so does a node whose sender has been silent for 3 seconds. A recorded boot replayed in order
 * then stays current for as long as the recording lasts. If a stale value matters, check sent_ms.
 *
 * @see tv_free() to release the lane. Freeing the context first ends the lane's subscription, and
 * the lane must still be freed after.
 */
typedef struct TVFastLane TVFastLane;

/**
 * @brief Called for each status message on a subscribed lane, and once more when the lane or its
 * context is freed.
 *
 * @param result TV_OK with a message, or TV_ERROR_MESSAGE_RECEIVE once the lane or its context
 *               has been freed.
 *               The TV_ERROR_MESSAGE_RECEIVE call is the last one, so user_data can be released
 *               in it. The other arguments are 0 or NULL in that call.
 * @param sender The sender's public key, as listed in the address book.
 * @param seq The sender's sequence number. It counts up from 1 each time the sender starts its
 *            lane.
 * @param sent_ms When the sender sent the message, in milliseconds since the Unix epoch, by the
 *                sender's clock. 0 if that clock was set before 1970.
 * @param data The payload.
 * @param len The payload length in bytes.
 * @param user_data The pointer given to tv_fast_lane_subscribe().
 *
 * The pointers are valid only during the callback; copy what is needed. The callback runs on one
 * of the context's threads, one call at a time. Those threads also run the engine, so return
 * quickly and hand slow work, such as a radio write, to another thread. It may call
 * tv_fast_lane_send() and tv_free() on the lane.
 */
typedef void (*TVFastLaneSubscribeCallback)(TVResult result, const TVKeyPublic* sender,
                                            uint64_t seq, uint64_t sent_ms, const uint8_t* data,
                                            size_t len, void* user_data);

/**
 * @brief Starts a fast lane for this node.
 *
 * @param context The context the lane runs on.
 * @param secret This node's Vertex secret key, used to sign every message.
 * @param peers The address book the engine is started with. It must contain this node. It is
 *              only read, so it can still be passed to tv_engine_start() afterwards.
 * @param port_offset Added to each node's port to get its fast lane port, for example 1000.
 *                    Must not be 0, and must be larger than the range of Vertex ports used on any
 *                    one host, so that no node's lane port is another node's Vertex port. With
 *                    nodes on ports 9000 to 9005 on one host, the offset must be at least 6.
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
 * replaced by the next one. Returns TV_ERROR_SIGN if the message could not be signed.
 */
extern TVResult tv_fast_lane_send(const TVFastLane* lane, const uint8_t* data, size_t len);

/**
 * @brief Delivers every status message from the other nodes to a callback, until the lane or its
 * context is freed.
 *
 * Messages that arrived before this call, or while the callback was busy, wait in the lane with
 * only the newest one per sender, and are delivered in the order their senders first had one
 * waiting.
 *
 * When the lane is freed with tv_free(), the callback runs once more with
 * TV_ERROR_MESSAGE_RECEIVE and is not called again. Calls can still arrive after tv_free()
 * returns; the TV_ERROR_MESSAGE_RECEIVE call is always the last one.
 *
 * Freeing the context ends the subscription of every lane on it in the same way, and tv_free() on
 * the context returns once each of those last calls has run, so it never waits on an open lane.
 * Those lanes must still be freed, and freeing them makes no further call.
 *
 * A lane has one subscription: a second call returns TV_ERROR_ARGUMENT. Once the context has been
 * freed, this returns TV_ERROR_MESSAGE_RECEIVE and the callback is never called.
 */
extern TVResult tv_fast_lane_subscribe(const TVFastLane* lane,
                                       TVFastLaneSubscribeCallback callback, void* user_data);

#endif  // TASHI_VERTEX_FAST_LANE_H

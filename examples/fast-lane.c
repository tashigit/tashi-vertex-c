/* Three nodes on this machine exchange status on the fast lane.
 *
 * Each node signs its status with its Vertex key and sends it straight to the others, outside
 * consensus. The same address book would also be passed to tv_engine_start(); the lane listens on
 * each node's port plus the offset (1000 here).
 *
 * Messages are queued in the lane until they are read, with only the newest one kept per sender,
 * so a message that arrives before tv_fast_lane_subscribe() is still delivered. */

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <tashi-vertex/tashi-vertex.h>

static void on_status(TVResult result, const TVKeyPublic* sender, uint64_t seq, uint64_t sent_ms,
                      const uint8_t* data, size_t len, void* user_data) {
  (void)sender;
  int node = *(int*)user_data;
  if (result != TV_OK) {
    /* The lane was freed. This is the last call, so user_data could be released here. */
    printf("node %d: lane closed\n", node);
    return;
  }
  printf("node %d: %.*s (seq %llu, sent at %llu ms)\n", node, (int)len, (const char*)data,
         (unsigned long long)seq, (unsigned long long)sent_ms);
}

static void pause_ms(long ms) {
  struct timespec wait = {0, ms * 1000 * 1000};
  nanosleep(&wait, NULL);
}

int main(void) {
  TVContext* context = NULL;
  if (tv_context_new(&context) != TV_OK) return 1;

  TVKeySecret keys[3];
  TVPeers* peers = NULL;
  tv_peers_new(3, &peers);
  for (int i = 0; i < 3; i++) {
    TVKeyPublic public_key;
    char address[32];
    tv_key_secret_generate(&keys[i]);
    tv_key_secret_to_public(&keys[i], &public_key);
    snprintf(address, sizeof address, "127.0.0.1:%d", 9700 + i);
    tv_peers_insert(peers, address, &public_key, 0);
  }

  TVFastLane* lanes[3];
  for (int i = 0; i < 3; i++) {
    if (tv_fast_lane_start(context, &keys[i], peers, 1000, &lanes[i]) != TV_OK) return 1;
  }

  /* Node 0 sends before anyone subscribes. Its status waits in the lanes of nodes 1 and 2. */
  const char* status = "{\"id\":0,\"role\":\"search\",\"lat\":1.2931234,\"lon\":103.8501234}";
  tv_fast_lane_send(lanes[0], (const uint8_t*)status, strlen(status));
  pause_ms(100);

  int ids[3] = {0, 1, 2};
  for (int i = 1; i < 3; i++) {
    if (tv_fast_lane_subscribe(lanes[i], on_status, &ids[i]) != TV_OK) return 1;
  }

  /* Node 1 moves and sends an update each step. */
  for (int step = 1; step <= 3; step++) {
    char update[64];
    snprintf(update, sizeof update, "{\"id\":1,\"role\":\"search\",\"step\":%d}", step);
    tv_fast_lane_send(lanes[1], (const uint8_t*)update, strlen(update));
    pause_ms(100);
  }

  /* Free the lanes before the context. Each subscribed lane makes one last call, and freeing the
   * context waits for it. */
  for (int i = 0; i < 3; i++) tv_free(lanes[i]);
  tv_free(peers);
  tv_free(context);
  return 0;
}

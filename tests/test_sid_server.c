/*
 ** Host test for the protocol code, no Pico SDK needed:
 **   gcc -Wall -Wextra -fsanitize=address,undefined -Isrc tests/test_sid_server.c src/sid_server.c -o /tmp/test_sid_server && /tmp/test_sid_server
 */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "sid_server.h"

static uint32_t queue[QUEUE_SIZE];
static size_t queue_len;
static uint8_t replies[65536];
static size_t replies_len;
static bool reply_ok;
static sid_client_t client;
static uint8_t msg[SID_HEADER_SIZE + 65535];

size_t sid_queue_free(void) { return QUEUE_SIZE - queue_len; }
void sid_queue_push(uint32_t command) { assert(queue_len < QUEUE_SIZE); queue[queue_len++] = command; }
void sid_queue_flush(void) { queue_len = 0; }
static int ntsc_clock;
void sid_set_clock(bool ntsc) { ntsc_clock = ntsc; }
bool sid_server_reply(sid_client_t *c, const uint8_t *data, size_t len) {
    assert(c == &client);
    if (!reply_ok) return false;
    memcpy(replies + replies_len, data, len);
    replies_len += len;
    return true;
}

static void reset(void) {
    memset(&client, 0, sizeof client);
    queue_len = replies_len = 0;
    reply_ok = true;
}

static size_t build(uint8_t *out, uint8_t command, size_t payload_len) {
    out[0] = command;
    out[1] = 0;
    out[2] = payload_len >> 8;
    out[3] = payload_len & 0xff;
    for (size_t i = 0; i < payload_len; i++) out[SID_HEADER_SIZE + i] = (uint8_t)(i + 1);
    return SID_HEADER_SIZE + payload_len;
}

static void expect(const uint8_t *data, size_t len) {
    assert(replies_len == len && memcmp(replies, data, len) == 0);
}
#define EXPECT(...) do { const uint8_t e[] = {__VA_ARGS__}; expect(e, sizeof e); } while (0)

int main(void) {
    size_t n;

    // Merged commands, delivered in every possible chunk size
    n = build(msg, TRY_WRITE, 8);
    n += build(msg + n, GET_VERSION, 0);
    n += build(msg + n, TRY_DELAY, 2);
    n += build(msg + n, GET_CONFIG_INFO, 0);
    for (size_t chunk = 1; chunk <= n; chunk++) {
        reset();
        for (size_t i = 0; i < n; i += chunk) {
            assert(sid_server_receive(&client, msg + i, n - i < chunk ? n - i : chunk));
        }
        EXPECT(OK, VERSION, SID_NETWORK_PROTOCOL_VERSION, OK, INFO, 0, 'S', 'i', 'd', 'P', 'i', 0);
        assert(queue_len == 3 && queue[0] == 0x01020304 && queue[1] == 0x05060708);
        assert(queue[2] == 0x01021e00); // TRY_DELAY
    }

    // Nothing happens until a write is complete
    reset();
    n = build(msg, TRY_WRITE, 8);
    assert(sid_server_receive(&client, msg, n - 1));
    assert(replies_len == 0 && queue_len == 0);

    // Lengths that are not whole writes are rejected
    for (size_t len = 1; len < 8; len++) {
        if (len == 4) continue;
        reset();
        n = build(msg, TRY_WRITE, len);
        assert(sid_server_receive(&client, msg, n));
        EXPECT(ERR);
        assert(queue_len == 0);
    }

    // The largest write fits an empty queue, then BUSY until flushed
    reset();
    n = build(msg, TRY_WRITE, SID_MAX_PAYLOAD);
    assert(sid_server_receive(&client, msg, n));
    assert(queue_len == QUEUE_SIZE);
    n = build(msg, TRY_WRITE, 4);
    n += build(msg + n, FLUSH, 0);
    n += build(msg + n, TRY_WRITE, 4);
    assert(sid_server_receive(&client, msg, n));
    EXPECT(OK, BUSY, OK, OK);
    assert(queue_len == 4); // 3 voices off and the write
    assert(queue[0] == 0x0400 && queue[1] == 0x0b00 && queue[2] == 0x1200);

    // Oversized commands are skipped and the stream stays in step
    reset();
    n = build(msg, TRY_WRITE, 65535);
    for (size_t i = 0; i < n; i += 1460) {
        assert(sid_server_receive(&client, msg + i, n - i < 1460 ? n - i : 1460));
    }
    n = build(msg, GET_CONFIG_COUNT, 0);
    n += build(msg + n, 99, 0);
    assert(sid_server_receive(&client, msg, n));
    EXPECT(ERR, COUNT, 1, ERR);
    assert(queue_len == 0);

    // Writes to a second SID only keep their delay
    reset();
    n = build(msg, TRY_WRITE, 4);
    msg[6] = 0x24;
    assert(sid_server_receive(&client, msg, n));
    EXPECT(OK);
    assert(queue_len == 1 && queue[0] == 0x01021e00);

    // Zero delays are not allowed
    reset();
    n = build(msg, TRY_DELAY, 2);
    msg[4] = msg[5] = 0;
    assert(sid_server_receive(&client, msg, n));
    EXPECT(ERR);

    // Reads play the writes and delay they carry, and always return 0
    reset();
    n = build(msg, TRY_READ, 7);
    n += build(msg + n, TRY_READ, 3);
    msg[n - 3] = msg[n - 2] = 0; // no delay
    n += build(msg + n, GET_VERSION, 0);
    assert(sid_server_receive(&client, msg, n));
    EXPECT(READ, 0, READ, 0, VERSION, SID_NETWORK_PROTOCOL_VERSION);
    assert(queue_len == 2 && queue[0] == 0x01020304 && queue[1] == 0x05061e00);

    // Reads of the wrong length are rejected
    for (size_t len = 0; len < 7; len++) {
        if (len == 3) continue;
        reset();
        n = build(msg, TRY_READ, len);
        assert(sid_server_receive(&client, msg, n));
        EXPECT(ERR);
        assert(queue_len == 0);
    }

    // A read that doesn't fit queues nothing, so the client can send it again
    reset();
    n = build(msg, TRY_WRITE, SID_MAX_PAYLOAD - 4);
    n += build(msg + n, TRY_READ, 7);
    assert(sid_server_receive(&client, msg, n));
    EXPECT(OK, BUSY);
    assert(queue_len == QUEUE_SIZE - 1);

    // Clock changes and resets wait for the queue to empty
    reset();
    ntsc_clock = -1;
    n = build(msg, TRY_SET_CLOCKING, 1);
    n += build(msg + n, TRY_RESET, 1);
    msg[n - 1] = 15;
    n += build(msg + n, TRY_RESET, 1);
    n += build(msg + n, TRY_SET_CLOCKING, 1);
    assert(sid_server_receive(&client, msg, n));
    EXPECT(OK, OK, BUSY, BUSY);
    assert(ntsc_clock == 1);
    assert(queue_len == SID_REGISTERS && queue[0] == 0 && queue[24] == 0x180f);

    // Stopping clears everything including the volume
    sid_server_stop();
    assert(queue_len == SID_REGISTERS && queue[24] == 0x1800);

    // The PIO overhead is subtracted, and short delays are made up by later ones
    uint32_t behind = 0;
    assert(sid_pio_word(0x000a1807, &behind) == 0x18070006 && behind == 0);
    assert(sid_pio_word(0x00010401, &behind) == 0x04010000 && behind == 3);
    assert(sid_pio_word(0x000a0402, &behind) == 0x04020003 && behind == 0);

    // A failed reply is reported
    reset();
    reply_ok = false;
    n = build(msg, GET_VERSION, 0);
    assert(!sid_server_receive(&client, msg, n));

    printf("All tests passed\n");
    return 0;
}

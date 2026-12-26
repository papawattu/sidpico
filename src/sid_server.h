#ifndef SID_SERVER_H_
#define SID_SERVER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "sid.h"

#define PORT "6581"  // the port users will be connecting to
#define BACKLOG 10     // how many pending connections queue will hold
#define DATA_READ_SIZE (65536 * 4 + 16384)
#define DATA_WRITE_SIZE 260

#define SID_PI				"SidPi"
#define DEFAULT_LATENCY		500000
#define DEFAULT_DELAY_MULTI	200
#define DEFAULT_THRESHOLD	1

#define	FLUSH				0
#define	TRY_SET_SID_COUNT	1
#define	MUTE				2
#define	TRY_RESET			3
#define	TRY_DELAY			4
#define	TRY_WRITE			5
#define	TRY_READ			6
#define	GET_VERSION			7
#define	TRY_SET_SAMPLING	8
#define	TRY_SET_CLOCKING	9
#define	GET_CONFIG_COUNT	10
#define	GET_CONFIG_INFO		11
#define	SET_SID_POSITION	12
#define	SET_SID_LEVEL		13
#define	TRY_SET_SID_MODEL	14
#define SET_THRESHOLD		15
#define SET_LATENCY			16
#define SET_DELAY_MULTI		17

#define OK					0
#define	BUSY				1
#define	ERR					2
#define	READ				3
#define	VERSION				4
#define	COUNT				5
#define	INFO				6

#define SID_NETWORK_PROTOCOL_VERSION	2

// Every command starts with: command, SID number, 16 bit big endian payload length
#define SID_HEADER_SIZE 4
// Each write is 4 bytes, so the largest payload accepted always fits an empty queue
#define SID_WRITE_SIZE 4
#define SID_MAX_PAYLOAD (QUEUE_SIZE * SID_WRITE_SIZE)
#define SID_MAX_REPLY 16

#define SID_REGISTERS 25        // writable registers, 0x00 to 0x18
#define SID_VOLUME_REG 0x18
#define SID_DUMMY_REG 0x1e      // writing here does nothing, used for plain delays
#define SID_ADDRESS_RANGE 0x20  // higher addresses are for extra SIDs, which we don't have

// SID clocks the PIO program needs per write on top of its delay count
#define SID_PIO_OVERHEAD 4

struct tcp_pcb;

// One per connection, TCP can split or merge commands so partial ones are kept here
typedef struct sid_client_ {
    struct tcp_pcb *pcb;
    size_t recv_len;    // bytes of the current command held in buffer_recv
    size_t skip_len;    // bytes still to discard from an oversized command
    uint8_t buffer_recv[SID_HEADER_SIZE + SID_MAX_PAYLOAD];
} sid_client_t;

// Handle received bytes, replying to each complete command.
// Returns false if a reply could not be sent and the connection should be dropped.
bool sid_server_receive(sid_client_t *client, const uint8_t *data, size_t len);

// Stop playback and reset the SID
void sid_server_stop(void);

// Convert a queued command (delay << 16 | reg << 8 | data) to the PIO word format.
// Delays shorter than the PIO can manage are carried in behind and made up later.
uint32_t sid_pio_word(uint32_t command, uint32_t *behind);

// Provided by the platform code
bool sid_server_reply(sid_client_t *client, const uint8_t *data, size_t len);
size_t sid_queue_free(void);
void sid_queue_push(uint32_t command);
void sid_queue_flush(void);
void sid_set_clock(bool ntsc);

void handleWritePacket(int dataLength);
void handleDelayPacket(int sidNumber, int cycles);
void invalidCommandException(void *errMsg);
void *sid_thread(void *ptr);
void signal_callback_handler(int signum);
void sigchld_handler(int s);

#endif

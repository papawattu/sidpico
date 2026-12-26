/*
 ** SidPi Server
 **
 ** Protocol handling only, no Pico or lwIP dependencies so it can be tested on a PC
 ** (see tests/test_sid_server.c)
 */

#include <string.h>
#include "sid_server.h"

static uint16_t read_be16(const uint8_t *p) {
	return (uint16_t)((p[0] << 8) | p[1]);
}

static uint32_t read_be32(const uint8_t *p) {
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint8_t queue_writes(const uint8_t *payload, size_t length) {
	if (length % SID_WRITE_SIZE != 0) {
		return ERR;
	}
	if (length / SID_WRITE_SIZE > sid_queue_free()) {
		return BUSY;
	}
	for (size_t i = 0; i < length; i += SID_WRITE_SIZE) {
		uint32_t command = read_be32(payload + i);
		if (((command >> 8) & 0xff) >= SID_ADDRESS_RANGE) {
			// For a SID we don't have, but its delay still counts
			command = (command & 0xffff0000u) | (SID_DUMMY_REG << 8);
		}
		sid_queue_push(command);
	}
	return OK;
}

static uint8_t queue_delay(const uint8_t *payload, size_t length) {
	if (length != 2 || read_be16(payload) == 0) {
		return ERR;
	}
	if (sid_queue_free() == 0) {
		return BUSY;
	}
	sid_queue_push(((uint32_t)read_be16(payload) << 16) | (SID_DUMMY_REG << 8));
	return OK;
}

// Writes, then a 16 bit delay and the register to read. The board can't read from the
// SID so the value is always 0, but the writes and delay still have to be played.
static uint8_t queue_read(const uint8_t *payload, size_t length) {
	if (length % SID_WRITE_SIZE != 3) {
		return ERR;
	}
	size_t writes = length - 3;
	uint16_t delay = read_be16(payload + writes);
	if (writes / SID_WRITE_SIZE + (delay > 0) > sid_queue_free()) {
		return BUSY;
	}
	queue_writes(payload, writes);
	if (delay > 0) {
		queue_delay(payload + writes, 2);
	}
	return READ;
}

static bool queue_idle(void) {
	return sid_queue_free() == QUEUE_SIZE;
}

// Write without a delay
static void queue_register(uint8_t reg, uint8_t data) {
	sid_queue_push(((uint32_t)reg << 8) | data);
}

static void queue_reset(uint8_t volume) {
	for (uint8_t reg = 0; reg < SID_REGISTERS; reg++) {
		queue_register(reg, reg == SID_VOLUME_REG ? volume : 0);
	}
}

// Drop everything queued and turn all voices off. The volume is left alone as
// players may carry on after a flush without setting it again.
static void flush(void) {
	sid_queue_flush();
	queue_register(0x04, 0);
	queue_register(0x0b, 0);
	queue_register(0x12, 0);
}

void sid_server_stop(void) {
	sid_queue_flush();
	queue_reset(0);
}

uint32_t sid_pio_word(uint32_t command, uint32_t *behind) {
	uint32_t delay = command >> 16;
	uint32_t overhead = SID_PIO_OVERHEAD + *behind;
	if (delay >= overhead) {
		delay -= overhead;
		*behind = 0;
	} else {
		*behind = overhead - delay;
		delay = 0;
	}
	return (command << 16) | delay;
}

// Handle one complete command
static bool process_command(sid_client_t *client, uint8_t command, const uint8_t *payload, size_t length) {
	uint8_t reply[SID_MAX_REPLY];
	size_t reply_len = 0;

	switch (command) {
	case TRY_WRITE:
		reply[reply_len++] = queue_writes(payload, length);
		break;
	case TRY_READ:
		reply[reply_len++] = queue_read(payload, length);
		if (reply[0] == READ) {
			reply[reply_len++] = 0;
		}
		break;
	case GET_VERSION:
		reply[reply_len++] = VERSION;
		reply[reply_len++] = SID_NETWORK_PROTOCOL_VERSION;
		break;
	case GET_CONFIG_INFO:
		reply[reply_len++] = INFO;
		reply[reply_len++] = 0;
		memcpy(reply + reply_len, SID_PI, sizeof SID_PI);
		reply_len += sizeof SID_PI;
		break;
	case GET_CONFIG_COUNT:
		reply[reply_len++] = COUNT;
		reply[reply_len++] = 1;
		break;
	case FLUSH:
		flush();
		reply[reply_len++] = OK;
		break;
	case TRY_DELAY:
		reply[reply_len++] = queue_delay(payload, length);
		break;
	case TRY_RESET:
		if (length != 1) {
			reply[reply_len++] = ERR;
		} else if (!queue_idle()) {
			reply[reply_len++] = BUSY;
		} else {
			queue_reset(payload[0]);
			reply[reply_len++] = OK;
		}
		break;
	case TRY_SET_CLOCKING:
		if (length != 1 || payload[0] > 1) {
			reply[reply_len++] = ERR;
		} else if (!queue_idle()) {
			reply[reply_len++] = BUSY;
		} else {
			sid_set_clock(payload[0] == 1);
			reply[reply_len++] = OK;
		}
		break;
	// Accepted but not implemented
	case TRY_SET_SID_COUNT:
	case MUTE:
	case TRY_SET_SAMPLING:
	case SET_SID_POSITION:
	case SET_SID_LEVEL:
	case TRY_SET_SID_MODEL:
		reply[reply_len++] = OK;
		break;
	default:
		reply[reply_len++] = ERR;
	}

	return sid_server_reply(client, reply, reply_len);
}

bool sid_server_receive(sid_client_t *client, const uint8_t *data, size_t len) {
	while (len > 0) {
		if (client->skip_len > 0) {
			size_t n = len < client->skip_len ? len : client->skip_len;
			client->skip_len -= n;
			data += n;
			len -= n;
			continue;
		}

		// Take only what the current header or payload still needs
		size_t needed = SID_HEADER_SIZE;
		if (client->recv_len >= SID_HEADER_SIZE) {
			needed += read_be16(client->buffer_recv + 2);
		}
		size_t n = needed - client->recv_len;
		if (n > len) {
			n = len;
		}
		memcpy(client->buffer_recv + client->recv_len, data, n);
		client->recv_len += n;
		data += n;
		len -= n;

		if (client->recv_len < SID_HEADER_SIZE) {
			continue;
		}

		size_t payload_len = read_be16(client->buffer_recv + 2);
		if (payload_len > SID_MAX_PAYLOAD) {
			const uint8_t err = ERR;
			client->skip_len = payload_len;
			client->recv_len = 0;
			if (!sid_server_reply(client, &err, 1)) {
				return false;
			}
			continue;
		}
		if (client->recv_len < SID_HEADER_SIZE + payload_len) {
			continue;
		}

		client->recv_len = 0;
		if (!process_command(client, client->buffer_recv[0], client->buffer_recv + SID_HEADER_SIZE, payload_len)) {
			return false;
		}
	}
	return true;
}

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
		sid_queue_push(read_be32(payload + i));
	}
	return OK;
}

// Handle one complete command
static bool process_command(sid_client_t *client, uint8_t command, const uint8_t *payload, size_t length) {
	uint8_t reply[SID_MAX_REPLY];
	size_t reply_len = 0;

	switch (command) {
	case TRY_WRITE:
		reply[reply_len++] = queue_writes(payload, length);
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
		sid_queue_flush();
		reply[reply_len++] = OK;
		break;
	// Accepted but not implemented
	case TRY_DELAY:
	case TRY_SET_SID_COUNT:
	case MUTE:
	case TRY_RESET:
	case TRY_READ:
	case TRY_SET_SAMPLING:
	case TRY_SET_CLOCKING:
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

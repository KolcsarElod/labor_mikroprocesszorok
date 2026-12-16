#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

#define PROTO_SOF0                  0xAAU
#define PROTO_SOF1                  0x55U

#define PROTO_TYPE_INPUT            0x01U
#define PROTO_TYPE_STATE            0x02U

#define PROTO_INPUT_FRAME_LEN       6U
#define PROTO_STATE_FRAME_LEN       15U
#define PROTO_MAX_FRAME_LEN         16U

typedef struct {
    uint8_t p2_paddle_y;
    uint8_t seq;
} ProtoInputPacket;

typedef struct {
    int16_t ball_x;
    int16_t ball_y;
    uint8_t p1_paddle_y;
    uint8_t p2_paddle_y;
    uint8_t score1;
    uint8_t score2;
    uint8_t game_state;
    uint8_t winner;
    uint8_t seq;
} ProtoStatePacket;

typedef enum {
    PROTO_RX_NONE = 0,
    PROTO_RX_INPUT = 1,
    PROTO_RX_STATE = 2
} ProtoRxType;

typedef struct {
    uint8_t buf[PROTO_MAX_FRAME_LEN];
    uint8_t idx;
    uint8_t expected_len;
} ProtoParser;

uint8_t Proto_Crc8(const uint8_t *data, uint8_t len);
uint8_t Proto_EncodeInput(const ProtoInputPacket *pkt, uint8_t *out_buf);
uint8_t Proto_EncodeState(const ProtoStatePacket *pkt, uint8_t *out_buf);

void Proto_ParserInit(ProtoParser *parser);
ProtoRxType Proto_ParserFeed(ProtoParser *parser, uint8_t byte,
                             ProtoInputPacket *out_input,
                             ProtoStatePacket *out_state);

#endif /* PROTOCOL_H */

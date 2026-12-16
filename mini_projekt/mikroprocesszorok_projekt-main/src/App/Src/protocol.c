#include "protocol.h"

uint8_t Proto_Crc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0x00U;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8U; b++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1U) ^ 0x07U);
            } else {
                crc = (uint8_t)(crc << 1U);
            }
        }
    }
    return crc;
}

uint8_t Proto_EncodeInput(const ProtoInputPacket *pkt, uint8_t *out_buf)
{
    out_buf[0] = PROTO_SOF0;
    out_buf[1] = PROTO_SOF1;
    out_buf[2] = PROTO_TYPE_INPUT;
    out_buf[3] = pkt->p2_paddle_y;
    out_buf[4] = pkt->seq;
    out_buf[5] = Proto_Crc8(&out_buf[2], 3U);
    return PROTO_INPUT_FRAME_LEN;
}

uint8_t Proto_EncodeState(const ProtoStatePacket *pkt, uint8_t *out_buf)
{
    uint16_t bx = (uint16_t)pkt->ball_x;
    uint16_t by = (uint16_t)pkt->ball_y;

    out_buf[0] = PROTO_SOF0;
    out_buf[1] = PROTO_SOF1;
    out_buf[2] = PROTO_TYPE_STATE;
    out_buf[3] = (uint8_t)(bx >> 8U);
    out_buf[4] = (uint8_t)(bx & 0xFFU);
    out_buf[5] = (uint8_t)(by >> 8U);
    out_buf[6] = (uint8_t)(by & 0xFFU);
    out_buf[7] = pkt->p1_paddle_y;
    out_buf[8] = pkt->p2_paddle_y;
    out_buf[9] = pkt->score1;
    out_buf[10] = pkt->score2;
    out_buf[11] = pkt->game_state;
    out_buf[12] = pkt->winner;
    out_buf[13] = pkt->seq;
    out_buf[14] = Proto_Crc8(&out_buf[2], 12U);
    return PROTO_STATE_FRAME_LEN;
}

void Proto_ParserInit(ProtoParser *parser)
{
    parser->idx = 0U;
    parser->expected_len = 0U;
}

ProtoRxType Proto_ParserFeed(ProtoParser *parser, uint8_t byte,
                             ProtoInputPacket *out_input,
                             ProtoStatePacket *out_state)
{
    if (parser->idx == 0U) {
        if (byte == PROTO_SOF0) {
            parser->buf[0] = byte;
            parser->idx = 1U;
        }
        return PROTO_RX_NONE;
    }

    if (parser->idx == 1U) {
        if (byte == PROTO_SOF1) {
            parser->buf[1] = byte;
            parser->idx = 2U;
        } else if (byte != PROTO_SOF0) {
            parser->idx = 0U;
        }
        return PROTO_RX_NONE;
    }

    if (parser->idx == 2U) {
        parser->buf[2] = byte;
        if (byte == PROTO_TYPE_INPUT) {
            parser->expected_len = PROTO_INPUT_FRAME_LEN;
            parser->idx = 3U;
        } else if (byte == PROTO_TYPE_STATE) {
            parser->expected_len = PROTO_STATE_FRAME_LEN;
            parser->idx = 3U;
        } else {
            parser->idx = (byte == PROTO_SOF0) ? 1U : 0U;
            if (parser->idx == 1U) {
                parser->buf[0] = PROTO_SOF0;
            }
        }
        return PROTO_RX_NONE;
    }

    parser->buf[parser->idx++] = byte;
    if (parser->idx < parser->expected_len) {
        return PROTO_RX_NONE;
    }

    uint8_t payload_len = (uint8_t)(parser->expected_len - 3U);
    uint8_t calc_crc = Proto_Crc8(&parser->buf[2], payload_len);
    uint8_t rx_crc = parser->buf[parser->expected_len - 1U];
    uint8_t pkt_type = parser->buf[2];

    parser->idx = 0U;
    parser->expected_len = 0U;

    if (calc_crc != rx_crc) {
        return PROTO_RX_NONE;
    }

    if ((pkt_type == PROTO_TYPE_INPUT) && (out_input != 0)) {
        out_input->p2_paddle_y = parser->buf[3];
        out_input->seq = parser->buf[4];
        return PROTO_RX_INPUT;
    }

    if ((pkt_type == PROTO_TYPE_STATE) && (out_state != 0)) {
        uint16_t bx = (uint16_t)(((uint16_t)parser->buf[3] << 8U) | parser->buf[4]);
        uint16_t by = (uint16_t)(((uint16_t)parser->buf[5] << 8U) | parser->buf[6]);
        out_state->ball_x = (int16_t)bx;
        out_state->ball_y = (int16_t)by;
        out_state->p1_paddle_y = parser->buf[7];
        out_state->p2_paddle_y = parser->buf[8];
        out_state->score1 = parser->buf[9];
        out_state->score2 = parser->buf[10];
        out_state->game_state = parser->buf[11];
        out_state->winner = parser->buf[12];
        out_state->seq = parser->buf[13];
        return PROTO_RX_STATE;
    }

    return PROTO_RX_NONE;
}

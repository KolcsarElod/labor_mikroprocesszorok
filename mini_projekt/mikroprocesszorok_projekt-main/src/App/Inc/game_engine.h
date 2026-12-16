#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

typedef enum {
    GAME_STATE_PLAYING = 0,
    GAME_STATE_POINT_PAUSE = 1,
    GAME_STATE_GAME_OVER = 2
} GameStateType;

typedef enum {
    WINNER_NONE = 0,
    WINNER_PLAYER_1 = 1,
    WINNER_PLAYER_2 = 2
} GameWinnerType;

typedef struct {
    int32_t ball_x_q4;
    int32_t ball_y_q4;
    int16_t ball_vx_q4;
    int16_t ball_vy_q4;
    uint8_t p1_paddle_y;
    uint8_t p2_paddle_y;
    uint8_t score1;
    uint8_t score2;
    GameStateType state;
    GameWinnerType winner;
    uint32_t state_timer_ms;
    uint8_t serve_dir;
    uint8_t seq;
} GameEngine;

void GameEngine_Init(GameEngine *ge);
void GameEngine_Step(GameEngine *ge, uint8_t p1_y, uint8_t p2_y, uint32_t dt_ms);
void GameEngine_ToSnapshot(const GameEngine *ge, ProtoStatePacket *out_pkt);

#endif /* GAME_ENGINE_H */

#include "game_engine.h"
#include "app_config.h"

#define Q4_ONE              16
#define BALL_VX_BASE_Q4     36
#define BALL_VX_MAX_Q4      64
#define BALL_VX_STEP_Q4     2
#define BALL_VY_BASE_Q4     18
#define BALL_VY_MAX_Q4      40

static uint8_t clamp_paddle_y(uint8_t y)
{
    uint8_t max_y = (uint8_t)(PONG_PLAY_BOTTOM - PONG_PADDLE_H + 1);
    if (y < PONG_PLAY_TOP) {
        return PONG_PLAY_TOP;
    }
    if (y > max_y) {
        return max_y;
    }
    return y;
}

static void reset_ball_to_center(GameEngine *ge, int8_t dir_x)
{
    int16_t center_x = (PONG_COURT_W - PONG_BALL_SIZE) / 2;
    int16_t center_y = ((PONG_PLAY_TOP + PONG_PLAY_BOTTOM) - PONG_BALL_SIZE) / 2;

    ge->ball_x_q4 = (int32_t)center_x * Q4_ONE;
    ge->ball_y_q4 = (int32_t)center_y * Q4_ONE;
    ge->ball_vx_q4 = (int16_t)(dir_x * BALL_VX_BASE_Q4);
    ge->ball_vy_q4 = (ge->serve_dir & 1U) ? BALL_VY_BASE_Q4 : -BALL_VY_BASE_Q4;
}

void GameEngine_Init(GameEngine *ge)
{
    uint8_t mid_y = (uint8_t)(((PONG_PLAY_TOP + PONG_PLAY_BOTTOM) - PONG_PADDLE_H) / 2);

    ge->p1_paddle_y = mid_y;
    ge->p2_paddle_y = mid_y;
    ge->score1 = 0U;
    ge->score2 = 0U;
    ge->state = GAME_STATE_PLAYING;
    ge->winner = WINNER_NONE;
    ge->state_timer_ms = 0U;
    ge->serve_dir = 0U;
    ge->seq = 0U;
    reset_ball_to_center(ge, 1);
}

static int16_t calc_bounce_vy(int16_t ball_y, uint8_t paddle_y)
{
    int16_t ball_center = (int16_t)(ball_y + (PONG_BALL_SIZE / 2));
    int16_t paddle_center = (int16_t)(paddle_y + (PONG_PADDLE_H / 2));
    int16_t offset = (int16_t)(ball_center - paddle_center);
    int16_t vy = (int16_t)(offset * 5);

    if (vy == 0) {
        vy = 8;
    }
    if (vy > BALL_VY_MAX_Q4) {
        vy = BALL_VY_MAX_Q4;
    } else if (vy < -BALL_VY_MAX_Q4) {
        vy = -BALL_VY_MAX_Q4;
    }
    return vy;
}

static void handle_point_scored(GameEngine *ge, uint8_t scorer)
{
    if (scorer == 1U) {
        ge->score1++;
    } else {
        ge->score2++;
    }

    if (ge->score1 >= PONG_WIN_SCORE) {
        ge->state = GAME_STATE_GAME_OVER;
        ge->winner = WINNER_PLAYER_1;
        ge->state_timer_ms = 0U;
    } else if (ge->score2 >= PONG_WIN_SCORE) {
        ge->state = GAME_STATE_GAME_OVER;
        ge->winner = WINNER_PLAYER_2;
        ge->state_timer_ms = 0U;
    } else {
        ge->state = GAME_STATE_POINT_PAUSE;
        ge->state_timer_ms = 0U;
        ge->serve_dir++;
        reset_ball_to_center(ge, (scorer == 1U) ? -1 : 1);
    }
}

void GameEngine_Step(GameEngine *ge, uint8_t p1_y, uint8_t p2_y, uint32_t dt_ms)
{
    ge->seq++;
    ge->p1_paddle_y = clamp_paddle_y(p1_y);
    ge->p2_paddle_y = clamp_paddle_y(p2_y);

    if (ge->state == GAME_STATE_GAME_OVER) {
        ge->state_timer_ms += dt_ms;
        if (ge->state_timer_ms >= PONG_GAME_OVER_MS) {
            ge->score1 = 0U;
            ge->score2 = 0U;
            ge->winner = WINNER_NONE;
            ge->state_timer_ms = 0U;
            ge->state = GAME_STATE_PLAYING;
            ge->serve_dir++;
            reset_ball_to_center(ge, (ge->serve_dir & 1U) ? 1 : -1);
        }
        return;
    }

    if (ge->state == GAME_STATE_POINT_PAUSE) {
        ge->state_timer_ms += dt_ms;
        if (ge->state_timer_ms >= PONG_SERVE_DELAY_MS) {
            ge->state_timer_ms = 0U;
            ge->state = GAME_STATE_PLAYING;
        }
        return;
    }

    ge->ball_x_q4 += ge->ball_vx_q4;
    ge->ball_y_q4 += ge->ball_vy_q4;

    int16_t bx = (int16_t)(ge->ball_x_q4 / Q4_ONE);
    int16_t by = (int16_t)(ge->ball_y_q4 / Q4_ONE);

    /* Top and bottom playfield wall collisions */
    if (by < PONG_PLAY_TOP) {
        by = PONG_PLAY_TOP;
        ge->ball_y_q4 = (int32_t)by * Q4_ONE;
        if (ge->ball_vy_q4 < 0) {
            ge->ball_vy_q4 = (int16_t)(-ge->ball_vy_q4);
        }
    } else if ((by + PONG_BALL_SIZE - 1) > PONG_PLAY_BOTTOM) {
        by = (int16_t)(PONG_PLAY_BOTTOM - PONG_BALL_SIZE + 1);
        ge->ball_y_q4 = (int32_t)by * Q4_ONE;
        if (ge->ball_vy_q4 > 0) {
            ge->ball_vy_q4 = (int16_t)(-ge->ball_vy_q4);
        }
    }

    /* Left paddle (Player 1) collision */
    if (ge->ball_vx_q4 < 0) {
        int16_t p1_right = PONG_P1_PADDLE_X + PONG_PADDLE_W;
        if ((bx <= p1_right) && ((bx + PONG_BALL_SIZE) >= PONG_P1_PADDLE_X)) {
            if (((by + PONG_BALL_SIZE - 1) >= ge->p1_paddle_y) &&
                (by <= (ge->p1_paddle_y + PONG_PADDLE_H - 1))) {
                bx = p1_right;
                ge->ball_x_q4 = (int32_t)bx * Q4_ONE;
                int16_t speed = (int16_t)(-ge->ball_vx_q4 + BALL_VX_STEP_Q4);
                if (speed > BALL_VX_MAX_Q4) {
                    speed = BALL_VX_MAX_Q4;
                }
                ge->ball_vx_q4 = speed;
                ge->ball_vy_q4 = calc_bounce_vy(by, ge->p1_paddle_y);
            }
        }
    }

    /* Right paddle (Player 2) collision */
    if (ge->ball_vx_q4 > 0) {
        int16_t p2_left = PONG_P2_PADDLE_X;
        int16_t p2_right = PONG_P2_PADDLE_X + PONG_PADDLE_W;
        if (((bx + PONG_BALL_SIZE) >= p2_left) && (bx <= p2_right)) {
            if (((by + PONG_BALL_SIZE - 1) >= ge->p2_paddle_y) &&
                (by <= (ge->p2_paddle_y + PONG_PADDLE_H - 1))) {
                bx = (int16_t)(p2_left - PONG_BALL_SIZE);
                ge->ball_x_q4 = (int32_t)bx * Q4_ONE;
                int16_t speed = (int16_t)(ge->ball_vx_q4 + BALL_VX_STEP_Q4);
                if (speed > BALL_VX_MAX_Q4) {
                    speed = BALL_VX_MAX_Q4;
                }
                ge->ball_vx_q4 = (int16_t)(-speed);
                ge->ball_vy_q4 = calc_bounce_vy(by, ge->p2_paddle_y);
            }
        }
    }

    /* Out-of-bounds scoring */
    if ((bx + PONG_BALL_SIZE) <= 0) {
        handle_point_scored(ge, 2U);
    } else if (bx >= PONG_COURT_W) {
        handle_point_scored(ge, 1U);
    }
}

void GameEngine_ToSnapshot(const GameEngine *ge, ProtoStatePacket *out_pkt)
{
    out_pkt->ball_x = (int16_t)(ge->ball_x_q4 / Q4_ONE);
    out_pkt->ball_y = (int16_t)(ge->ball_y_q4 / Q4_ONE);
    out_pkt->p1_paddle_y = ge->p1_paddle_y;
    out_pkt->p2_paddle_y = ge->p2_paddle_y;
    out_pkt->score1 = ge->score1;
    out_pkt->score2 = ge->score2;
    out_pkt->game_state = (uint8_t)ge->state;
    out_pkt->winner = (uint8_t)ge->winner;
    out_pkt->seq = ge->seq;
}

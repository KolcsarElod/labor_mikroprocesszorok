#include "renderer.h"
#include "app_config.h"
#include "game_engine.h"
#include "OLED.h"
#include <stdio.h>

static void draw_filled_rect(int16_t x0, int16_t y0, int16_t w, int16_t h, OLED_COLOR color)
{
    for (int16_t dy = 0; dy < h; dy++) {
        int16_t py = (int16_t)(y0 + dy);
        if ((py < 0) || (py >= PONG_SCREEN_H)) {
            continue;
        }
        for (int16_t dx = 0; dx < w; dx++) {
            int16_t px = (int16_t)(x0 + dx);
            if ((px >= 0) && (px < PONG_SCREEN_W)) {
                OLED_DrawPixel((uint8_t)px, (uint8_t)py, color);
            }
        }
    }
}

void Renderer_Init(void)
{
    OLED_Init();
    OLED_Fill(Black);
    OLED_UpdateScreen();
}

static void draw_confetti(const ConfettiSystem *cs)
{
    for (uint8_t i = 0U; i < CONFETTI_COUNT; i++) {
        const ConfettiParticle *p = &cs->particles[i];
        int16_t px = (int16_t)(p->x_q4 / 16);
        int16_t py = (int16_t)(p->y_q4 / 16);
        draw_filled_rect(px, py, (int16_t)p->size, (int16_t)p->size, White);
    }
}

static void draw_game_over(bool local_won, ConfettiSystem *confetti, uint32_t seed_tick)
{
    if (local_won) {
        if (confetti->active == 0U) {
            Confetti_Start(confetti, seed_tick);
        } else {
            Confetti_Step(confetti);
        }
        draw_confetti(confetti);

        /* Keep "Winner" (6 * 16 = 96px wide, 26px tall) readable over confetti */
        draw_filled_rect(12, 16, 104, 32, Black);
        OLED_DrawRectangle(12, 16, 115, 47, White);
        OLED_SetCursor(16, 19);
        OLED_WriteString("Winner", Font_16x26, White);
    } else {
        Confetti_Reset(confetti);
        OLED_SetCursor(24, 19);
        OLED_WriteString("Loser", Font_16x26, White);
    }
}

void Renderer_DrawFrame(uint8_t role, const ProtoStatePacket *state,
                        ConfettiSystem *confetti, bool link_ok,
                        uint32_t seed_tick)
{
    bool is_master = (role == PONG_ROLE_MASTER);
    char score_buf[8];

    OLED_Fill(Black);

    if (state->game_state == (uint8_t)GAME_STATE_GAME_OVER) {
        bool local_won = (is_master && (state->winner == (uint8_t)WINNER_PLAYER_1)) ||
                         (!is_master && (state->winner == (uint8_t)WINNER_PLAYER_2));
        draw_game_over(local_won, confetti, seed_tick);
        OLED_UpdateScreen();
        return;
    }

    Confetti_Reset(confetti);

    /* Small score at top of each player's respective OLED (starts at 0) */
    uint8_t local_score = is_master ? state->score1 : state->score2;
    snprintf(score_buf, sizeof(score_buf), "%u", (unsigned int)local_score);
    OLED_SetCursor(61, 0);
    OLED_WriteString(score_buf, Font_6x8, White);

    if (!is_master && !link_ok) {
        OLED_SetCursor(2, 0);
        OLED_WriteString("SYNC", Font_6x8, White);
    }

    /* Top boundary line separating HUD score from playfield */
    OLED_Line(0, PONG_PLAY_TOP - 1, PONG_SCREEN_W - 1, PONG_PLAY_TOP - 1, White);

    /* Draw local player's paddle */
    if (is_master) {
        draw_filled_rect(PONG_P1_PADDLE_X, state->p1_paddle_y,
                         PONG_PADDLE_W, PONG_PADDLE_H, White);
    } else {
        draw_filled_rect(PONG_P2_PADDLE_X - PONG_SCREEN_W, state->p2_paddle_y,
                         PONG_PADDLE_W, PONG_PADDLE_H, White);
    }

    /* Draw ball projected into this OLED's viewport (clips seamlessly at seam) */
    int16_t view_x0 = is_master ? 0 : PONG_SCREEN_W;
    int16_t local_ball_x = (int16_t)(state->ball_x - view_x0);
    draw_filled_rect(local_ball_x, state->ball_y,
                     PONG_BALL_SIZE, PONG_BALL_SIZE, White);

    OLED_UpdateScreen();
}

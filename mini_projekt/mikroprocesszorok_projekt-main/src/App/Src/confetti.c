#include "confetti.h"
#include "app_config.h"
#include <stdbool.h>

static uint16_t lfsr_next(ConfettiSystem *cs)
{
    uint16_t bit = (uint16_t)(cs->lfsr & 1U);
    cs->lfsr >>= 1U;
    if (bit != 0U) {
        cs->lfsr ^= 0xB400U;
    }
    if (cs->lfsr == 0U) {
        cs->lfsr = 0xACE1U;
    }
    return cs->lfsr;
}

static void respawn_particle(ConfettiSystem *cs, ConfettiParticle *p, bool random_y)
{
    uint16_t r1 = lfsr_next(cs);
    uint16_t r2 = lfsr_next(cs);

    p->x_q4 = (int16_t)((r1 % PONG_SCREEN_W) * 16U);
    p->y_q4 = random_y ? (int16_t)((r2 % PONG_SCREEN_H) * 16U) : 0;
    p->vx_q4 = (int8_t)((int16_t)(r1 & 0x0FU) - 8);
    p->vy_q4 = (int8_t)(12 + (r2 & 0x0FU));
    p->size = (uint8_t)(1U + ((r1 >> 8U) & 1U));
}

void Confetti_Reset(ConfettiSystem *cs)
{
    cs->active = 0U;
}

void Confetti_Start(ConfettiSystem *cs, uint32_t seed)
{
    cs->lfsr = (uint16_t)((seed & 0xFFFFU) ^ 0xACE1U);
    if (cs->lfsr == 0U) {
        cs->lfsr = 0xACE1U;
    }

    for (uint8_t i = 0U; i < CONFETTI_COUNT; i++) {
        respawn_particle(cs, &cs->particles[i], true);
    }
    cs->active = 1U;
}

void Confetti_Step(ConfettiSystem *cs)
{
    if (cs->active == 0U) {
        return;
    }

    for (uint8_t i = 0U; i < CONFETTI_COUNT; i++) {
        ConfettiParticle *p = &cs->particles[i];
        p->x_q4 += p->vx_q4;
        p->y_q4 += p->vy_q4;

        if (p->x_q4 < 0) {
            p->x_q4 += (int16_t)(PONG_SCREEN_W * 16);
        } else if (p->x_q4 >= (PONG_SCREEN_W * 16)) {
            p->x_q4 -= (int16_t)(PONG_SCREEN_W * 16);
        }

        if (p->y_q4 >= (PONG_SCREEN_H * 16)) {
            respawn_particle(cs, p, false);
        }
    }
}

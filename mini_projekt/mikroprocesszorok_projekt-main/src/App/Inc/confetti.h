#ifndef CONFETTI_H
#define CONFETTI_H

#include <stdint.h>

#define CONFETTI_COUNT 20U

typedef struct {
    int16_t x_q4;
    int16_t y_q4;
    int8_t vx_q4;
    int8_t vy_q4;
    uint8_t size;
} ConfettiParticle;

typedef struct {
    ConfettiParticle particles[CONFETTI_COUNT];
    uint16_t lfsr;
    uint8_t active;
} ConfettiSystem;

void Confetti_Reset(ConfettiSystem *cs);
void Confetti_Start(ConfettiSystem *cs, uint32_t seed);
void Confetti_Step(ConfettiSystem *cs);

#endif /* CONFETTI_H */

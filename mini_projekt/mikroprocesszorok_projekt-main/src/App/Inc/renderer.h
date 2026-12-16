#ifndef RENDERER_H
#define RENDERER_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"
#include "confetti.h"

void Renderer_Init(void);
void Renderer_DrawFrame(uint8_t role, const ProtoStatePacket *state,
                        ConfettiSystem *confetti, bool link_ok,
                        uint32_t seed_tick);

#endif /* RENDERER_H */

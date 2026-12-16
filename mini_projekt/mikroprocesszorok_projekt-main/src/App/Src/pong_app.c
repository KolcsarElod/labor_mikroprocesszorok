#include "pong_app.h"
#include "app_config.h"
#include "adc_pot.h"
#include "uart_link.h"
#include "game_engine.h"
#include "confetti.h"
#include "renderer.h"
#include "main.h"

static GameEngine s_engine;
static ConfettiSystem s_confetti;
static ProtoStatePacket s_shadow_state;
static uint32_t s_last_frame_ms = 0U;
static uint8_t s_remote_p2_y = 0U;
static uint8_t s_slave_seq = 0U;

void PongApp_Init(void)
{
    Renderer_Init();
    AdcPot_Init();
    UartLink_Init(PONG_UART_BAUD);
    GameEngine_Init(&s_engine);
    Confetti_Reset(&s_confetti);

    GameEngine_ToSnapshot(&s_engine, &s_shadow_state);
    s_remote_p2_y = s_engine.p2_paddle_y;
    s_last_frame_ms = HAL_GetTick();

#if (PONG_NODE_ROLE == PONG_ROLE_MASTER)
    HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, GPIO_PIN_SET);
#else
    HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, GPIO_PIN_RESET);
#endif
}

void PongApp_RunLoopIteration(void)
{
    uint32_t now_ms = HAL_GetTick();
    UartLink_Poll(now_ms);

    uint32_t elapsed_ms = now_ms - s_last_frame_ms;
    if (elapsed_ms < PONG_FRAME_PERIOD_MS) {
        return;
    }
    s_last_frame_ms = now_ms;

    uint8_t local_y = AdcPot_GetPaddleY();
    AdcPot_StartSample();

#if (PONG_NODE_ROLE == PONG_ROLE_MASTER)
    ProtoInputPacket rx_in;
    bool link_ok = UartLink_GetLatestInput(&rx_in, now_ms, PONG_LINK_TIMEOUT_MS);
    if (link_ok) {
        s_remote_p2_y = rx_in.p2_paddle_y;
    }

    GameEngine_Step(&s_engine, local_y, s_remote_p2_y, elapsed_ms);

    ProtoStatePacket snap;
    GameEngine_ToSnapshot(&s_engine, &snap);
    UartLink_SendState(&snap);

    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, link_ok ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin,
                      (snap.game_state == (uint8_t)GAME_STATE_GAME_OVER) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    Renderer_DrawFrame(PONG_ROLE_MASTER, &snap, &s_confetti, link_ok, now_ms);
#else
    ProtoInputPacket tx_in;
    tx_in.p2_paddle_y = local_y;
    tx_in.seq = s_slave_seq++;
    UartLink_SendInput(&tx_in);

    bool link_ok = UartLink_GetLatestState(&s_shadow_state, now_ms, PONG_LINK_TIMEOUT_MS);
    if (!link_ok) {
        s_shadow_state.p2_paddle_y = local_y;
    }

    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, link_ok ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin,
                      (s_shadow_state.game_state == (uint8_t)GAME_STATE_GAME_OVER) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    Renderer_DrawFrame(PONG_ROLE_SLAVE, &s_shadow_state, &s_confetti, link_ok, now_ms);
#endif
}

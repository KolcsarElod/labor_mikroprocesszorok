#include "uart_link.h"
#include "stm32f4xx_hal.h"

#define RX_RING_SIZE 128U

static volatile uint8_t s_rx_ring[RX_RING_SIZE];
static volatile uint8_t s_rx_head = 0U;
static volatile uint8_t s_rx_tail = 0U;

static ProtoParser s_parser;
static ProtoInputPacket s_latest_input;
static ProtoStatePacket s_latest_state;
static bool s_has_input = false;
static bool s_has_state = false;
static uint32_t s_last_rx_ms = 0U;

static void uart_write_bytes(const uint8_t *data, uint8_t len)
{
    for (uint8_t i = 0U; i < len; i++) {
        while ((USART6->SR & USART_SR_TXE) == 0U) {
        }
        USART6->DR = data[i];
    }
    while ((USART6->SR & USART_SR_TC) == 0U) {
    }
}

void UartLink_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef gpio = {0};

    Proto_ParserInit(&s_parser);
    s_rx_head = 0U;
    s_rx_tail = 0U;
    s_has_input = false;
    s_has_state = false;
    s_last_rx_ms = 0U;

    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_USART6_CLK_ENABLE();

    /* PG14 -> USART6_TX (Arduino D1), PG9 -> USART6_RX (Arduino D0) */
    gpio.Pin = GPIO_PIN_9 | GPIO_PIN_14;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF8_USART6;
    HAL_GPIO_Init(GPIOG, &gpio);

    USART6->CR1 = 0U;
    USART6->CR2 = 0U;
    USART6->CR3 = 0U;

    uint32_t pclk2 = HAL_RCC_GetPCLK2Freq();
    USART6->BRR = (pclk2 + (baudrate / 2U)) / baudrate;

    USART6->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;

    HAL_NVIC_SetPriority(USART6_IRQn, 1U, 0U);
    HAL_NVIC_EnableIRQ(USART6_IRQn);
}

void UartLink_IRQHandler(void)
{
    uint32_t sr = USART6->SR;

    if ((sr & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) != 0U) {
        uint8_t byte = (uint8_t)(USART6->DR & 0xFFU);
        if ((sr & USART_SR_RXNE) != 0U) {
            uint8_t next_head = (uint8_t)((s_rx_head + 1U) % RX_RING_SIZE);
            if (next_head != s_rx_tail) {
                s_rx_ring[s_rx_head] = byte;
                s_rx_head = next_head;
            }
        }
    }
}

void UartLink_Poll(uint32_t now_ms)
{
    while (s_rx_tail != s_rx_head) {
        uint8_t byte = s_rx_ring[s_rx_tail];
        s_rx_tail = (uint8_t)((s_rx_tail + 1U) % RX_RING_SIZE);

        ProtoInputPacket rx_in;
        ProtoStatePacket rx_st;
        ProtoRxType rx_type = Proto_ParserFeed(&s_parser, byte, &rx_in, &rx_st);
        if (rx_type == PROTO_RX_INPUT) {
            s_latest_input = rx_in;
            s_has_input = true;
            s_last_rx_ms = now_ms;
        } else if (rx_type == PROTO_RX_STATE) {
            s_latest_state = rx_st;
            s_has_state = true;
            s_last_rx_ms = now_ms;
        }
    }
}

void UartLink_SendInput(const ProtoInputPacket *pkt)
{
    uint8_t frame[PROTO_INPUT_FRAME_LEN];
    uint8_t len = Proto_EncodeInput(pkt, frame);
    uart_write_bytes(frame, len);
}

void UartLink_SendState(const ProtoStatePacket *pkt)
{
    uint8_t frame[PROTO_STATE_FRAME_LEN];
    uint8_t len = Proto_EncodeState(pkt, frame);
    uart_write_bytes(frame, len);
}

bool UartLink_GetLatestInput(ProtoInputPacket *out_pkt, uint32_t now_ms, uint32_t timeout_ms)
{
    if (!s_has_input || ((now_ms - s_last_rx_ms) > timeout_ms)) {
        return false;
    }
    *out_pkt = s_latest_input;
    return true;
}

bool UartLink_GetLatestState(ProtoStatePacket *out_pkt, uint32_t now_ms, uint32_t timeout_ms)
{
    if (!s_has_state || ((now_ms - s_last_rx_ms) > timeout_ms)) {
        return false;
    }
    *out_pkt = s_latest_state;
    return true;
}

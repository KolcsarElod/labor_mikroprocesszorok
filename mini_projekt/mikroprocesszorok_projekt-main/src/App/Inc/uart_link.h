#ifndef UART_LINK_H
#define UART_LINK_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

void UartLink_Init(uint32_t baudrate);
void UartLink_Poll(uint32_t now_ms);

void UartLink_SendInput(const ProtoInputPacket *pkt);
void UartLink_SendState(const ProtoStatePacket *pkt);

bool UartLink_GetLatestInput(ProtoInputPacket *out_pkt, uint32_t now_ms, uint32_t timeout_ms);
bool UartLink_GetLatestState(ProtoStatePacket *out_pkt, uint32_t now_ms, uint32_t timeout_ms);

void UartLink_IRQHandler(void);

#endif /* UART_LINK_H */

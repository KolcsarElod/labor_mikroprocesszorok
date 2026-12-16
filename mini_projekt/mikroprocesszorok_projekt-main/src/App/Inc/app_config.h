#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

/* Node role selection (override via compiler -DPONG_NODE_ROLE=... or here) */
#define PONG_ROLE_MASTER            1U  /* Left Nucleo + Left OLED + P1 Pot */
#define PONG_ROLE_SLAVE             2U  /* Right Nucleo + Right OLED + P2 Pot */

#ifndef PONG_NODE_ROLE
#define PONG_NODE_ROLE              PONG_ROLE_MASTER
#endif

/* Display & unified virtual court geometry (two 128x64 OLEDs side-by-side) */
#define PONG_SCREEN_W               128
#define PONG_SCREEN_H               64
#define PONG_COURT_W                (PONG_SCREEN_W * 2)

/* Top HUD band holds small per-player score; playfield sits below divider */
#define PONG_PLAY_TOP               10
#define PONG_PLAY_BOTTOM            63

/* Paddle & ball dimensions (pixels) */
#define PONG_PADDLE_W               3
#define PONG_PADDLE_H               14
#define PONG_P1_PADDLE_X            4
#define PONG_P2_PADDLE_X            (PONG_COURT_W - 4 - PONG_PADDLE_W)
#define PONG_BALL_SIZE              4

/* Rules & timing */
#define PONG_WIN_SCORE              5U
#define PONG_FRAME_PERIOD_MS        33U     /* ~30 FPS fixed update */
#define PONG_SERVE_DELAY_MS         600U    /* Pause before ball launches */
#define PONG_GAME_OVER_MS           5000U   /* 5 seconds Winner/Loser screen */
#define PONG_LINK_TIMEOUT_MS        500U    /* Slave watchdog timeout */

/* Inter-board UART link (USART6: PG14=TX, PG9=RX) */
#define PONG_UART_BAUD              115200U

#endif /* APP_CONFIG_H */

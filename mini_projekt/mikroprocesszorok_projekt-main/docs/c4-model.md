# Dual-STM32 Nucleo Pong — Analysis & C4 Architecture Design

> **Source analyzed:** [`docs/description.md`](./description.md)

---

## 1. Requirements Analysis & Open Hardware Questions

### 1.1 Explicit Requirements from `description.md`
1. **Dual-MCU Platform:** Two STM32 Nucleo boards interconnected via **UART**.
2. **Game:** Two-player **Pong**.
3. **Player Controls:** Two **potentiometers** (one per player) controlling the vertical position of each player's paddle (*"visszaütő"*).
4. **Dual-Screen Display:** Two small **OLED displays** placed side-by-side:
   - **Left OLED:** Displays Player 1's paddle on the left side.
   - **Right OLED:** Displays Player 2's paddle on the right side.
5. **Cross-Screen Ball Traversal:** When the ball reaches the inner edge of the left display, it continues from the left edge of the right display, and vice versa.
6. **Per-Screen Score Display:** Initial score is `0` for each player, rendered in small text at the **top of each player's respective OLED** (Player 1's score on the Left OLED, Player 2's score on the Right OLED).
7. **Win Condition & End-Game Screens:** First player to reach **5 points** wins, and gameplay stops:
   - Winning player's OLED displays **`"Winner"`** along with an animated **confetti effect**.
   - Losing player's OLED displays **`"Loser"`**.
8. **Auto-Restart:** The end-game screen runs for **5 seconds**, after which a new game automatically starts (scores reset to `0–0`).

### 1.2 Open Hardware & Implementation Details to Confirm
Before writing firmware in `src/`, the following implementation choices should be confirmed:
- **STM32 Nucleo target & language:** Exact Nucleo board / MCU (e.g., Nucleo-F446RE, Nucleo-F103RB, Nucleo-G071RB) and toolchain (STM32Cube HAL C, LL, bare-metal, or Assembly).
- **OLED hardware:** Controller IC and bus (e.g., SSD1306 over I2C or SPI) and resolution (assumed `128×64` per screen → `256×64` combined virtual court).
- **Synchronization topology (Architectural Choice):**
  - **Recommended — Authoritative Host (Master / Slave):** Node A (Left) acts as the single source of truth for ball physics, scoring (`WIN_SCORE = 5`), and the 5-second restart timer, sending state snapshots over UART to Node B (Right) while Node B sends Player 2's potentiometer position back. This guarantees both displays always agree on score, ball position, and when `Winner`/`Loser` triggers.
  - **Alternative — Ball-Ownership Handoff (Peer-to-Peer):** Each board simulates the ball while on its own OLED and sends a handoff packet at the center boundary. (Requires extra state sync for scoring and simultaneous 5-second restart.)
- **Electrical wiring:** UART `TX ↔ RX` crossover, **common GND** between both Nucleo boards, and 3.3 V logic levels for potentiometers and OLEDs.

---

## 2. C4 Model Design

This design adopts the **Authoritative Host (Node A / Master) + Remote Node (Node B / Slave)** topology over a unified virtual coordinate space (`[0 .. 2W-1] × [0 .. H-1]`), where `W` and `H` are the single-OLED width and height (e.g., `128 × 64`).

---

### Level 1: System Context Diagram

Shows how the two players interact with the Dual-Nucleo Pong system.

```mermaid
flowchart TB
    P1(["Player 1 (Left)<br/>&lt;&lt;Person&gt;&gt;<br/>Controls left paddle"])
    P2(["Player 2 (Right)<br/>&lt;&lt;Person&gt;&gt;<br/>Controls right paddle"])

    SYS["Dual-Nucleo Pong System<br/>&lt;&lt;Software &amp; Hardware System&gt;&gt;<br/>2-player Pong across two UART-linked STM32 Nucleo boards<br/>with dual OLEDs, top-of-screen scores (to 5), Winner confetti &amp; auto-restart"]

    P1 -- "Turns left potentiometer<br/>(Analog paddle control)" --> SYS
    P2 -- "Turns right potentiometer<br/>(Analog paddle control)" --> SYS
    SYS -- "Left court, P1 paddle, P1 score,<br/>Winner (+confetti) / Loser screen" --> P1
    SYS -- "Right court, P2 paddle, P2 score,<br/>Winner (+confetti) / Loser screen" --> P2
```

---

### Level 2: Container Diagram

Zooms into the system boundary to show the physical peripherals and the two firmware containers running on the two STM32 Nucleo boards.

```mermaid
flowchart LR
    P1(["Player 1<br/>&lt;&lt;Person&gt;&gt;"])
    P2(["Player 2<br/>&lt;&lt;Person&gt;&gt;"])

    subgraph SYSTEM["Dual-Nucleo Pong System"]
        direction TB

        subgraph LEFT_NODE["Left Station (Master)"]
            POT1["Left Potentiometer<br/>&lt;&lt;Hardware&gt;&gt;<br/>0–3.3 V divider"]
            FW_A["Node A Firmware (Master)<br/>&lt;&lt;STM32 Nucleo Application&gt;&gt;<br/>Samples P1 ADC, runs Pong physics &amp; scoring,<br/>manages 5s game-over reset, renders Left OLED"]
            OLED1["Left OLED Display<br/>&lt;&lt;Hardware&gt;&gt;<br/>Court [0..W-1], P1 score,<br/>Winner+confetti / Loser"]
        end

        subgraph RIGHT_NODE["Right Station (Slave)"]
            POT2["Right Potentiometer<br/>&lt;&lt;Hardware&gt;&gt;<br/>0–3.3 V divider"]
            FW_B["Node B Firmware (Slave)<br/>&lt;&lt;STM32 Nucleo Application&gt;&gt;<br/>Samples P2 ADC, sends paddle pos,<br/>receives state, renders Right OLED"]
            OLED2["Right OLED Display<br/>&lt;&lt;Hardware&gt;&gt;<br/>Court [W..2W-1], P2 score,<br/>Winner+confetti / Loser"]
        end
    end

    P1 -- "Adjusts" --> POT1
    P2 -- "Adjusts" --> POT2

    POT1 -- "Analog Voltage<br/>(ADC Channel)" --> FW_A
    FW_A -- "Framebuffer<br/>(I2C / SPI)" --> OLED1
    OLED1 -- "Visual Output" --> P1

    POT2 -- "Analog Voltage<br/>(ADC Channel)" --> FW_B
    FW_B -- "Framebuffer<br/>(I2C / SPI)" --> OLED2
    OLED2 -- "Visual Output" --> P2

    FW_A <-- "State, Score &amp; Input Frames<br/>(UART TX/RX + GND)" --> FW_B
```

---

### Level 3: Component Diagram

Shows the internal software components inside each STM32 Nucleo firmware container. Both boards can share a single codebase with a compile-time or GPIO-pin role selector (`ROLE_MASTER` / `ROLE_SLAVE`).

#### 3.1 Node A Firmware (Master / Left Nucleo)

```mermaid
flowchart TB
    POT1["Left Potentiometer<br/>&lt;&lt;Hardware&gt;&gt;"]
    OLED1["Left OLED Display<br/>&lt;&lt;Hardware&gt;&gt;"]
    FW_B["Node B Firmware<br/>&lt;&lt;External Container&gt;&gt;"]

    subgraph NODE_A["Node A Firmware (Master)"]
        TICK["Tick Scheduler<br/>&lt;&lt;Component&gt;&gt;<br/>Hardware Timer (60 Hz / ~16.6 ms)"]
        ADC_A["ADC Input &amp; Filter<br/>&lt;&lt;Component&gt;&gt;<br/>ADC sampling, EMA smoothing,<br/>maps 12-bit value to p1_paddle_y"]
        ENGINE["Pong Game Engine &amp; FSM<br/>&lt;&lt;Component&gt;&gt;<br/>Unified court (2W x H), ball physics,<br/>scoring to 5, 5s Game-Over timer &amp; reset"]
        UART_A["UART Protocol Handler<br/>&lt;&lt;Component&gt;&gt;<br/>Framing, CRC-8, RX/TX ring buffers<br/>(Interrupt / DMA)"]
        RENDER_A["Left Viewport &amp; Effects Renderer<br/>&lt;&lt;Component&gt;&gt;<br/>Draws P1 score at top, P1 paddle, ball (x &lt; W),<br/>or Winner (+Confetti Animator) / Loser"]
        DISP_A["OLED Display Driver<br/>&lt;&lt;Component&gt;&gt;<br/>Framebuffer flush over I2C/SPI"]
    end

    POT1 -- "Analog" --> ADC_A
    TICK -- "Triggers 60 Hz step" --> ENGINE
    ADC_A -- "p1_paddle_y" --> ENGINE
    UART_A -- "p2_paddle_y" --> ENGINE
    ENGINE -- "GameStateSnapshot" --> UART_A
    ENGINE -- "GameStateSnapshot" --> RENDER_A
    RENDER_A -- "1-bit Framebuffer" --> DISP_A
    DISP_A -- "I2C / SPI" --> OLED1
    UART_A <-- "UART TX/RX" --> FW_B
```

#### 3.2 Node B Firmware (Slave / Right Nucleo)

```mermaid
flowchart TB
    POT2["Right Potentiometer<br/>&lt;&lt;Hardware&gt;&gt;"]
    OLED2["Right OLED Display<br/>&lt;&lt;Hardware&gt;&gt;"]
    FW_A["Node A Firmware<br/>&lt;&lt;External Container&gt;&gt;"]

    subgraph NODE_B["Node B Firmware (Slave)"]
        TICK_B["Tick Scheduler<br/>&lt;&lt;Component&gt;&gt;<br/>Fixed-rate 60 Hz input &amp; render timer"]
        ADC_B["ADC Input &amp; Filter<br/>&lt;&lt;Component&gt;&gt;<br/>ADC sampling, EMA smoothing,<br/>maps 12-bit value to p2_paddle_y"]
        UART_B["UART Protocol Handler<br/>&lt;&lt;Component&gt;&gt;<br/>Sends InputPacket, validates &amp;<br/>unpacks GameStateSnapshot"]
        STATE_CACHE["Local State Shadow<br/>&lt;&lt;Component&gt;&gt;<br/>Holds latest valid snapshot +<br/>link-loss timeout watchdog"]
        RENDER_B["Right Viewport &amp; Effects Renderer<br/>&lt;&lt;Component&gt;&gt;<br/>Draws P2 score at top, P2 paddle, ball (x' = x - W),<br/>or Winner (+Confetti Animator) / Loser"]
        DISP_B["OLED Display Driver<br/>&lt;&lt;Component&gt;&gt;<br/>Framebuffer flush over I2C/SPI"]
    end

    POT2 -- "Analog" --> ADC_B
    TICK_B -- "Triggers sample &amp; send" --> ADC_B
    ADC_B -- "p2_paddle_y" --> UART_B
    UART_B -- "Updated snapshot" --> STATE_CACHE
    TICK_B -- "Triggers frame draw" --> RENDER_B
    STATE_CACHE -- "Read state" --> RENDER_B
    RENDER_B -- "1-bit Framebuffer" --> DISP_B
    DISP_B -- "I2C / SPI" --> OLED2
    UART_B <-- "UART TX/RX" --> FW_A
```

---

### 3.3 Game State Lifecycle & Dynamic Behavior

#### Game State Machine (Managed by Node A)

```mermaid
stateDiagram-v2
    [*] --> PLAYING : Init (score1 = 0, score2 = 0)
    PLAYING --> PLAYING : Ball hits paddle/wall or crosses screen seam
    PLAYING --> POINT_SCORED : Ball passes behind P1 or P2 paddle
    POINT_SCORED --> PLAYING : Neither score == 5 (reset ball to center)
    POINT_SCORED --> GAME_OVER : score1 == 5 or score2 == 5
    GAME_OVER --> GAME_OVER : 5s timer active (Winner + confetti / Loser)
    GAME_OVER --> PLAYING : 5s elapsed (reset scores to 0-0, restart)
```

#### Tick, Cross-Screen Ball & End-Game Flow

```mermaid
sequenceDiagram
    participant P2 as Node B (Slave / Right)
    participant UART as UART Link (115200+ bps)
    participant P1 as Node A (Master / Left)

    Note over P1,P2: Every ~16.6 ms (60 FPS)
    P2->>P2: Sample Pot2 ADC & filter -> p2_y
    P2->>UART: TX InputPacket(p2_y, seq, crc8)
    UART->>P1: RX InputPacket (DMA/IRQ)

    P1->>P1: Sample Pot1 ADC & filter -> p1_y
    P1->>P1: Step Ball/FSM (check paddles, walls, score == 5, 5s timer)

    P1->>UART: TX StatePacket(ball_x, ball_y, p1_y, p2_y, score1, score2, game_state, winner, crc8)
    UART->>P2: RX StatePacket

    alt game_state == PLAYING
        P1->>P1: Draw small score1 at top + P1 paddle
        P2->>P2: Draw small score2 at top + P2 paddle
        alt ball_x < W (Left Screen)
            P1->>P1: Draw ball at (ball_x, ball_y)
        else ball_x >= W (Right Screen)
            P2->>P2: Draw ball at (ball_x - W, ball_y)
        end
    else game_state == GAME_OVER (5 seconds)
        alt winner == PLAYER_1
            P1->>P1: Draw "Winner" + animated confetti particles
            P2->>P2: Draw "Loser"
        else winner == PLAYER_2
            P1->>P1: Draw "Loser"
            P2->>P2: Draw "Winner" + animated confetti particles
        end
    end
```

---

### Level 4: Code-Level Design Notes (Blueprint for `src/`)

1. **Unified Coordinate Space (assuming two 128×64 OLEDs):**
   - Global X: `0 .. 255` (`LEFT_OLED = 0..127`, `RIGHT_OLED = 128..255`).
   - Global Y: `0 .. 63` on both screens, with a reserved top HUD band (e.g., `y = 0..9`) for the small score digit (`0`..`5`) centered at the top of each player's display, or an unblocked playfield where the small score sits at the top edge.
   - **Boundary Continuity:** When `ball_x` crosses `127 → 128` (going right) or `128 → 127` (going left), each renderer clips the ball against its `[0 .. 127]` viewport so the transition from the edge of one OLED to the edge of the other is seamless.

2. **Compact Binary UART Protocol (e.g., 115200 bps, 8N1):**
   - Fixed-size framed packets with Start-of-Frame (`0xAA 0x55`) and `CRC-8` checksum:
     - **Slave → Master (`InputPacket`, 6 bytes):** `[0xAA, 0x55, p2_y, flags, seq, crc8]`
     - **Master → Slave (`StatePacket`, 13 bytes):** `[0xAA, 0x55, ball_x_hi, ball_x_lo, ball_y, p1_y, p2_y, score1, score2, game_state, winner, seq, crc8]`
   - At 115200 bps (~11.5 KB/s), 19 bytes total per tick at 60 Hz consumes `< 10%` of link bandwidth (~1.14 KB/s).

3. **Winner Confetti Effect & 5-Second Auto-Restart:**
   - **Confetti Animator:** Runs locally inside the winning node's `Viewport & Effects Renderer` when `game_state == GAME_OVER` and `local_player == winner`. Uses a lightweight fixed array of ~16–24 particles `(x, y, vx, vy, size)` updated each 60 Hz frame with integer/fixed-point arithmetic and pseudo-random LFSR respawning—zero extra UART traffic required.
   - **5-Second Timer:** Node A counts `300` ticks at 60 Hz (`5000 ms` via `HAL_GetTick()` or timer ticks) in `GAME_OVER`, then resets `score1 = 0`, `score2 = 0`, centers the ball, sets `game_state = PLAYING`, and broadcasts the fresh state.

4. **Potentiometer Jitter Mitigation:**
   - Apply an Exponential Moving Average (`filtered = (3 * filtered + raw) / 4`) plus a small hysteresis/deadband to the 12-bit ADC readings (`0..4095`) before scaling to `0 .. (H - PADDLE_HEIGHT)`.

5. **Proposed Module Layout under `src/`:**
   - `src/app/` — `game_engine.c/.h`, `renderer.c/.h`, `confetti.c/.h`, `protocol.c/.h`
   - `src/drivers/` — `adc_pot.c/.h`, `oled_ssd1306.c/.h`, `uart_link.c/.h`
   - `src/main.c` — Role initialization (`MASTER` vs `SLAVE`) & 60 Hz main loop

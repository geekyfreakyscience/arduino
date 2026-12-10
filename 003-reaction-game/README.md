# Arduino Geometry Dash — Cube & Rocket Mode 🟩🚀

An Arduino-powered mini-game inspired by **Geometry Dash**, featuring cube jump & auto-jump physics, multi-height blocks, a 5-step staircase leading to a second-floor platform, a particle portal, and a rocket mode with top/bottom crystals!

Built from scratch as a DIY electronics and gaming project for **Arduino Uno**.

## 🎬 YouTube Short

**I Built an AWESOME Arduino Geometry Dash Game! 🟩🚀 Cube & Rocket Mode!**

[Watch the video on YouTube](https://youtube.com/shorts/J-M3HXDYxsw)

## 🎮 Game Features

- **Cube Mode** – Automatic forward motion with single-tap jumps and rapid auto-jumps while holding the touch sensor.
- **Blocks & Stairs** – Single and double spikes, wide blocks of varying heights, and a 5-step staircase (small, medium, large, medium, small).
- **Second-Floor Section** – Climb up onto a higher platform right after the staircase, jump over an obstacle on top, and descend back to the ground.
- **Particle Portal** – After roughly 10 seconds, regular obstacles stop and a particle-emitting portal appears.
- **Rocket Mode** – Entering the portal transforms the player into a rocket with a cube pilot inside, smooth thrust/gravity control, exhaust flame particles, and crystals on the ceiling and ground.
- **Non-Blocking Loop** – Uses `millis()` instead of `delay()` for smooth animation and fixed-size arrays suited for Arduino Uno memory.
- **Score & Game Over** – Live score display, a `GAME OVER` screen, and instant restart on touch.

## 🧰 Hardware Components

- Arduino Uno or compatible board
- 128x64 OLED display (SSD1306, I2C, address `0x3C`)
- TTP223 capacitive touch sensor
- Jumper wires
- Breadboard (optional)

## 🔌 Wiring

### OLED Display (I2C)

| OLED Display | Arduino Uno |
|---|---|
| VCC | Compatible power pin for your OLED module (5V or 3.3V) |
| GND | GND |
| SDA | A4 |
| SCL | A5 |

### Touch Sensor

| TTP223 Sensor | Arduino Pin | Function |
|---|---|---|
| VCC | 5V | Power supply |
| GND | GND | Ground |
| OUT | D2 | Touch signal (`HIGH` when touched) |

The sketch uses `INPUT` mode on pin `D2` and detects a touch when the signal is `HIGH`.

> Note: I2C pins may differ on other Arduino boards. Check your board's pinout before connecting the display.

## 📚 Required Libraries

Install these libraries through the Arduino IDE Library Manager:

- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)
- [Adafruit SSD1306](https://github.com/adafruit/Adafruit-SSD1306)

The sketch also uses standard Arduino libraries:

- Wire

## 💻 Source Code

Open your game sketch in Arduino IDE (for example, `Geometry-Dash.ino`).

## 🚀 How to Upload

1. Connect the OLED display and TTP223 touch sensor to your Arduino Uno.
2. Install the required Adafruit libraries.
3. Open the sketch in Arduino IDE.
4. Select **Arduino Uno** as your board.
5. Select the correct COM port.
6. Upload the sketch.
7. Touch the TTP223 sensor to jump and play.

## 🕹️ Controls

| Input | Cube Mode Action | Rocket Mode Action |
|---|---|---|
| Tap D2 | Jump | — |
| Hold D2 | Repeated rapid jumps | Smooth upward thrust (with flame particles) |
| Release D2 | Fall under gravity | Smooth descent under gravity |

## 🏁 Game Rules

- Jump over spikes and land on top of blocks to climb the 5-step staircase and cross the second-floor obstacle.
- Enter the portal after ~10 seconds to switch into rocket mode.
- Avoid hitting spikes, block sides, or top/bottom crystals in rocket mode.
- When `GAME OVER` appears, touch the sensor to start a new run and beat your score!

---

**Stay curious. Keep experimenting!** 🧪

# Arduino Racing Game — Turbo Boost 🏎️🔥

An awesome Arduino-powered racing game featuring pseudo-3D graphics, challenging turns, incoming traffic and a TURBO BOOST mode!

Built from scratch as a DIY electronics and gaming project by **GeekyFreaky Science**.

## 🎬 YouTube Short

**I Built an AWESOME Arduino Racing Game! 🏎️🔥 TURBO BOOST & Crazy Speed!**

[Watch the video on YouTube](https://www.youtube.com/shorts/343SUBgqqmk)

## 🎮 Game Features

- **Pseudo-3D Racing Track** – A perspective-based racing road with dynamically changing curves.
- **Motorcycle Control** – Steer left and right using physical buttons.
- **Dynamic Traffic** – Avoid incoming cars appearing in three different lanes.
- **TURBO BOOST** – Activate turbo mode for increased speed and more responsive steering.
- **Animated Graphics** – Custom motorcycle and car sprites with scaling and movement effects.
- **Speed Indicator** – Monitor your current speed in km/h.
- **Lap Counter** – Track your progress as you cover more distance.
- **Collision Detection** – Avoid other vehicles and stay on the road.
- **Game Over Screen** – Displays the reason for the crash, current lap and speed.
- **Restart Function** – Press any button to start a new race.

## 🧰 Hardware Components

- Arduino Uno or compatible board
- 128x64 OLED display (SSD1306, I2C)
- 3 push buttons
- 3 pull-down resistors (10kΩ recommended)
- Jumper wires
- Breadboard (optional)

## 🔌 Wiring

### OLED Display (I2C)

| OLED Display | Arduino Uno |
|---|---|
| VCC | Compatible power pin for your OLED module |
| GND | GND |
| SDA | A4 |
| SCL | A5 |

### Control Buttons

| Button | Arduino Pin | Function |
|---|---|---|
| Left | D2 | Steer left |
| Right | D3 | Steer right |
| Turbo | D4 | Toggle turbo mode |

**Button wiring:** Connect one side of each button to 5V and the other side to its Arduino input pin. Use a 10kΩ pull-down resistor between each input pin and GND.

The sketch uses `INPUT` mode and detects a pressed button as `HIGH`.

> Note: I2C pins may differ on other Arduino boards. Check your board's pinout before connecting the display.

## 📚 Required Libraries

Install these libraries through the Arduino IDE Library Manager:

- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)
- [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306)

The sketch also uses standard Arduino libraries:

- Wire
- SPI

## 💻 Source Code

The complete Arduino sketch is available in:

`Racing-Game.ino`

## 🚀 How to Upload

1. Connect the OLED display and control buttons to your Arduino.
2. Install the required Adafruit libraries.
3. Open `Racing-Game.ino` in Arduino IDE.
4. Select your Arduino board.
5. Select the correct COM port.
6. Upload the sketch.
7. Press any button to start the game.

## 🕹️ Controls

| Button | Action |
|---|---|
| D2 | Steer left |
| D3 | Steer right |
| D4 | Activate / deactivate TURBO |

### Turbo Boost

Turbo is a toggle mode:
- Press once to activate TURBO BOOST.
- Press again to deactivate it.

Turbo increases the motorcycle's speed and makes steering more responsive.

## 🏁 Game Rules

- Stay on the road.
- Avoid incoming traffic.
- Navigate the randomly generated turns.
- Use turbo to increase your speed.
- Reach higher laps and beat your own progress!

The game ends when the motorcycle leaves the road or collides with another vehicle.

## 📺 More Projects

Explore more DIY electronics, Arduino projects, science experiments and unusual inventions on the **GeekyFreaky Science** YouTube channel.

[Subscribe to GeekyFreaky Science](https://www.youtube.com/channel/UCdIgNo2-Fv08pP4q0kkm3lw)

---

**Stay curious. Keep experimenting!** 🧪

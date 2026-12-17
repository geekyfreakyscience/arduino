# 3D Aircraft Arcade ✈️

A retro-style pseudo-3D aircraft arcade game built with **Arduino Uno / Nano** and a 128×64 monochrome OLED display.

Pilot your aircraft through a field of incoming obstacles, dodge columns, collect points, and reach the mysterious portal to complete your flight!

The game uses a custom perspective projection engine to create a 3D-style flying experience on a small monochrome display — without any external graphics hardware.

## 🎬 YouTube Demo

**3D Aircraft Arcade — Arduino OLED Game**

[Watch the video on YouTube](https://youtube.com/shorts/xRy16vebqQU)

## 🎮 Game Features

- **Pseudo-3D Graphics** – Perspective projection creates a sense of depth on a 128×64 OLED display.
- **Aircraft Controls** – Steer left and right using two push buttons.
- **Smooth Banking & Yaw** – The aircraft visually tilts and shifts while turning.
- **Dynamic Obstacles** – Twelve randomly positioned columns approach the aircraft.
- **Collision Detection** – Hitting an obstacle ends the current run.
- **Progressive Difficulty** – Flight speed gradually increases as your score grows.
- **Live HUD** – Displays the current score and flight speed.
- **Portal Event** – A rotating portal appears 10 seconds after the game starts.
- **Victory Animation** – Entering the portal triggers a spinning aircraft animation followed by a victory screen.
- **Game Over & Restart** – Displays your final score and allows an instant restart using either button.
- **Frame-Rate Independent Movement** – Uses `millis()` and delta-time calculations for smooth gameplay.

## 🧰 Hardware Components

- Arduino Uno or Arduino Nano
- 128×64 SSD1306 OLED display (I²C, address `0x3C`)
- 2 × momentary push buttons
- Jumper wires
- Breadboard (optional)

## 🔌 Wiring

### OLED Display (I²C)

| OLED Display | Arduino Uno / Nano |
|---|---|
| GND | GND |
| VCC | 5V* |
| SDA | A4 |
| SCL | A5 |

### Push Buttons

| Button | Arduino Pin | Function |
|---|---|---|
| Right Button | D2 | Steer right |
| Left Button | D3 | Steer left |

Connect the other contact of each push button to **GND**.

The sketch uses the internal pull-up resistors through `INPUT_PULLUP`, so no external pull-up resistors are required.

When a button is pressed, its corresponding digital input reads `LOW`.

\* Check the voltage requirements of your particular OLED module before connecting VCC. Use 5V only if supported by the module; otherwise use the voltage specified by its manufacturer.

> **Note:** I²C pins may differ on other Arduino boards. Check your board's pinout before connecting the display.

## 📚 Required Arduino Libraries

Install the following libraries using the Arduino IDE Library Manager:

- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)
- [Adafruit SSD1306](https://github.com/adafruit/Adafruit-SSD1306)

The sketch also uses standard Arduino libraries:

- `Wire.h` – I²C communication.
- `math.h` – Trigonometric functions for aircraft rotation and graphics.

These standard libraries are included with the Arduino toolchain.

## 💻 Source Code

The main game sketch is located here:

[`3d-aircraft-arcade.ino`](3d-aircraft-arcade.ino)

Open the file using the Arduino IDE.

## 🚀 How to Upload

1. Connect the OLED display and both push buttons to your Arduino board.
2. Install the required Adafruit libraries.
3. Open `3d-aircraft-arcade.ino` in the Arduino IDE.
4. Select **Arduino Uno** or **Arduino Nano** under Tools → Board.
5. Select the correct COM port under Tools → Port.
6. Verify and compile the sketch.
7. Upload the program to your Arduino.
8. Wait for the game to initialize on the OLED display.
9. Press either button to steer your aircraft!

## 🕹️ Controls

| Input | Action |
|---|---|
| D3 — Left Button | Move the aircraft left |
| D2 — Right Button | Move the aircraft right |
| Either button (Game Over screen) | Restart the game |

The aircraft automatically moves forward. Your job is to steer around the incoming obstacles.

## 🏁 Game Rules

1. The aircraft starts flying automatically.
2. Steer left and right to avoid the approaching columns.
3. Each successfully passed obstacle adds **1 point** to your score.
4. Flight speed increases as your score grows.
5. After approximately 10 seconds, a rotating portal appears.
6. Fly into the portal to complete the game.
7. Entering the portal triggers a short aircraft animation.
8. The victory screen displays your final score.
9. If you hit an obstacle, the game ends and displays `CRASH!`.
10. Press either button to restart and try again!

## ⚙️ Game Configuration

You can customize the gameplay by modifying the constants near the beginning of the sketch.

### Obstacle Settings

| Parameter | Default Value | Description |
|---|---:|---|
| `OBSTACLE_COUNT` | 12 | Number of active obstacles |
| `SPAWN_DISTANCE` | 42.0 | Distance between obstacle spawn positions |
| `COLLISION_DISTANCE` | 1.0 | Collision detection distance |

### Aircraft Settings

| Parameter | Default Value | Description |
|---|---:|---|
| `PLAYER_SPEED` | 4.0 | Horizontal movement speed |
| `MAX_PLAYER_X` | 5.0 | Maximum horizontal movement limit |

### Flight Speed

| Parameter | Default Value | Description |
|---|---:|---|
| `BASE_SPEED` | 5.0 | Initial flight speed |
| `SPEED_INCREMENT` | 0.15 | Speed increase per collected point |
| `MAX_SPEED` | 15.0 | Maximum flight speed |

The main configuration looks like this:

```cpp
#define OBSTACLE_COUNT 12

const float PLAYER_SPEED = 4.0f;
const float MAX_PLAYER_X = 5.0f;

const float BASE_SPEED = 5.0f;
const float SPEED_INCREMENT = 0.15f;
const float MAX_SPEED = 15.0f;

const float SPAWN_DISTANCE = 42.0f;
const float COLLISION_DISTANCE = 1.0f;
```

Experiment with these values to adjust the game difficulty, aircraft responsiveness, and obstacle density.

## 🖥️ OLED Display Compatibility

The sketch uses an SSD1306 OLED display with:

- Resolution: `128 × 64`
- I²C address: `0x3C`
- I²C communication speed: `400 kHz`

The display address is configured here:

```cpp
#define OLED_ADDRESS 0x3C
```

If your OLED module uses another I²C address, update this definition.

### I²C Speed Adjustment

The sketch initializes I²C at 400 kHz for faster screen updates:

```cpp
Wire.begin();
Wire.setClock(400000);
```

If your display flickers, fails to initialize, or behaves unreliably, try reducing the I²C clock speed to 100 kHz:

```cpp
Wire.begin();
Wire.setClock(100000);
```

## 🧩 How It Works

The game uses a lightweight custom rendering system designed for Arduino boards.

### Perspective Projection

Objects are positioned in a virtual 3D-style world using X, Y, and Z coordinates.

The projection functions convert world coordinates into OLED screen coordinates:

- Objects appear smaller when they are far away.
- Objects grow as they approach the aircraft.
- Obstacles are rendered using rectangles and triangles to simulate depth.

### Aircraft Animation

The aircraft is drawn using lines and triangles.

Its visual appearance changes dynamically:

- Banking rotation when turning.
- Smooth yaw movement.
- Additional rotation during the portal-entry animation.

### Obstacle Management

The game maintains a fixed array of 12 obstacles.

When an obstacle passes the aircraft:

- The score increases by one.
- The obstacle is repositioned farther ahead.
- A new random horizontal position and height are generated.

This approach avoids dynamic memory allocation and keeps the game suitable for Arduino Uno and Nano.

### Portal System

The portal is spawned approximately 10 seconds after the game starts.

It features:

- Perspective scaling.
- Two concentric circles.
- Four rotating marker points.
- A portal-entry animation.
- A final victory screen.

## 📁 Repository Structure

```text
004-3d-aircraft-arcade/
├── README.md
└── 3d-aircraft-arcade.ino
```

## 🧪 Technical Notes

- Designed for Arduino Uno and Arduino Nano.
- Uses a monochrome SSD1306 OLED display.
- Uses fixed-size arrays for obstacle management.
- No external graphics libraries beyond Adafruit GFX and SSD1306.
- No external sensors required.
- Uses `millis()` for game timing and frame-independent movement.
- Uses `randomSeed(analogRead(A0))` to initialize obstacle randomness.

---

**Stay curious. Keep experimenting!** 🧪✈️

# 3D Aircraft Arcade

A small pseudo-3D aircraft arcade game built with an Arduino and a 128×64 I²C OLED display.

Pilot the aircraft left and right, avoid incoming obstacles, collect points, and reach the portal that appears during the flight. The game uses a simple perspective projection to create a 3D-style effect on a monochrome display.

> **Video:** [VIDEO_LINK_HERE](VIDEO_LINK_HERE)

## Features

- Pseudo-3D perspective view on a 128×64 OLED.
- Aircraft with smooth banking and yaw effects while turning.
- Two-button controls.
- Twelve moving obstacles.
- Score increases when obstacles are passed.
- Flight speed gradually increases with the score.
- A portal appears after 10 seconds.
- Entering the portal starts a short aircraft animation and then displays the victory screen.
- A crash screen displays the final score and allows the player to restart.

## Hardware

- Arduino Uno or Arduino Nano
- 128×64 SSD1306 I²C OLED display
- 2 momentary push buttons
- Jumper wires
- Breadboard (optional)

## Wiring

### OLED display

| OLED pin | Arduino Uno / Nano |
|---|---|
| GND | GND |
| VCC | 5V* |
| SCL | A5 |
| SDA | A4 |

### Push buttons

| Control | Arduino pin |
|---|---|
| Right button | D2 |
| Left button | D3 |
| Other contact of each button | GND |

The sketch configures both buttons as `INPUT_PULLUP`. Each button should connect its assigned digital pin to GND when pressed.

\* Check the voltage requirements of your particular OLED module before connecting VCC. Use 5V only if the module supports it; otherwise use the voltage specified by its manufacturer.

## Required Arduino libraries

Install these libraries using the Arduino IDE Library Manager:

- **Adafruit GFX Library**
- **Adafruit SSD1306**

`Wire.h` and `math.h` are included with the Arduino toolchain.

## Installation

1. Install the required libraries.
2. Connect the OLED display and buttons as shown above.
3. Open `3D_Aircraft_Arcade.ino` in the Arduino IDE.
4. Select your board (Arduino Uno or Arduino Nano).
5. Select the correct port.
6. Verify and upload the sketch.

The display is configured for I²C address `0x3C`. If your module uses a different address, update `OLED_ADDRESS` in the sketch.

## Controls

| Button | Action |
|---|---|
| D3 — Left | Move the aircraft left |
| D2 — Right | Move the aircraft right |
| Either button on the crash screen | Restart the game |

## Gameplay

- Avoid the columns approaching from the distance.
- Each successfully passed obstacle adds one point.
- The aircraft's forward speed increases as the score rises, up to the configured maximum.
- A portal appears 10 seconds after a new game starts.
- Fly into the portal to complete the game.
- Hitting an obstacle ends the run and shows the final score.

## Configuration

The main gameplay settings are defined near the top of the sketch:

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

You can adjust these values to experiment with obstacle density, steering response, and game difficulty.

## Display compatibility

The sketch initializes I²C at 400 kHz for faster display updates. If your OLED module or wiring is unreliable at that speed, change:

```cpp
Wire.setClock(400000);
```

to:

```cpp
Wire.setClock(100000);
```

## Repository structure

```text
3d-aircraft-arcade/
├── README.md
└── 3D_Aircraft_Arcade.ino
```

## License

Choose a license before publishing this project. For example, you can add an MIT `LICENSE` file if you want others to be able to reuse, modify, and distribute the code under its terms.

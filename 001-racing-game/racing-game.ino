
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================================
// DISPLAY CONFIGURATION
// ============================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ============================================================
// CONTROL BUTTON PINS
// ============================================================

const int BTN_LEFT  = 2;
const int BTN_RIGHT = 3;
const int BTN_TURBO = 4;

// ============================================================
// GAME PARAMETERS
// ============================================================

// Player motorcycle position and steering
float bikeX = 64.0;
float tilt = 0.0;

// Speed and road curve parameters
float spd = 49.0;
float crv = 0.0;
float tgt = 0.0;
float ph = 0.0;

// Game state flags
bool strt = true;
bool over = false;
bool turbo = false;
bool prevTurboBtn = false;

// Game timers and counters
unsigned long tCrv = 0;
unsigned long dist = 0;
unsigned long tSpn = 0;
unsigned long lastTurboToggle = 0;

int lap = 1;

const char* rsn = "CRASH!";

// ============================================================
// TRAFFIC CAR STRUCTURE
// ============================================================

struct Car {
  bool on;     // True when the car is active
  float ln;    // Relative lane position
  float z;     // Distance along the road (0.0 to 1.0)
};

Car cars[3];

// ============================================================
// CUSTOM SPRITES
// ============================================================

// Motorcycle sprite (16x16 pixels)
static const unsigned char PROGMEM motoBmp[] = {
  0x03,0xC0, 0x07,0xE0, 0x04,0x20, 0x07,0xE0,
  0x03,0xC0, 0x07,0xE0, 0x0F,0xF0, 0x1B,0xD8,
  0x33,0xCC, 0x13,0xC8, 0x07,0xE0, 0x2E,0x74,
  0x6C,0x36, 0x7E,0x7E, 0x3F,0xFC, 0x1F,0xF8
};

// Traffic car sprite (16x12 pixels)
static const unsigned char PROGMEM carBmp[] = {
  0x07,0xE0, 0x0F,0xF0, 0x08,0x10, 0x1F,0xF8,
  0x3F,0xFC, 0x37,0xEC, 0x3F,0xFC, 0x3F,0xFC,
  0x38,0x1C, 0x38,0x1C, 0x38,0x1C, 0x18,0x18
};

// ============================================================
// ROAD PERSPECTIVE FUNCTIONS
// ============================================================

// Calculate the horizontal center of the road at depth z.
float rCX(float z) {
  return 64.0 + crv * 34.0 * z * z;
}

// Calculate the road half-width at depth z.
float rHW(float z) {
  return 7.0 + z * 46.0;
}

// ============================================================
// INPUT HANDLING
// ============================================================

// Check whether any control button is pressed.
bool anyBtnPressed() {
  return digitalRead(BTN_LEFT) == HIGH ||
         digitalRead(BTN_RIGHT) == HIGH ||
         digitalRead(BTN_TURBO) == HIGH;
}

// ============================================================
// GAME RESET
// ============================================================

void resetGame() {
  bikeX = 64.0;
  tilt = 0.0;

  spd = 49.0;
  crv = 0.0;
  tgt = 0.0;

  strt = true;
  turbo = false;

  // Prevent an already-held turbo button from triggering immediately.
  prevTurboBtn = (digitalRead(BTN_TURBO) == HIGH);

  tCrv = millis() + 1800;
  lap = 1;
  dist = 0;

  over = false;
  rsn = "CRASH!";

  tSpn = millis();

  // Remove all traffic cars.
  for (int i = 0; i < 3; i++) {
    cars[i].on = false;
  }
}

// ============================================================
// SPRITE RENDERING
// ============================================================

// Draw a scalable 16-pixel-wide sprite from PROGMEM.
//
// b    - Sprite bitmap
// rows - Sprite height in pixels
// cx   - Horizontal center position
// by   - Bottom Y coordinate
// sc   - Scaling factor
// sk   - Horizontal tilt offset

void spr(const uint8_t* b, int rows, int cx, int by, float sc, int sk) {
  int dw = max(4, (int)(16.0 * sc));
  int dh = max(3, (int)(rows * sc));

  int sx = cx - dw / 2;
  int sy = by - dh;

  for (int dy = 0; dy < dh; dy++) {

    // Map the destination row to the original sprite row.
    int sr = min(rows - 1, (dy * rows) / dh);

    uint16_t bits =
      ((uint16_t)pgm_read_byte(&b[sr * 2]) << 8) |
      pgm_read_byte(&b[sr * 2 + 1]);

    // Apply horizontal displacement for the motorcycle tilt.
    int sh = (sk * (dh - dy)) / max(1, dh);

    for (int dx = 0; dx < dw; dx++) {

      int px = sx + dx + sh;
      int py = sy + dy;

      // Draw only pixels inside the visible game area.
      if (px >= 0 && px < SCREEN_WIDTH &&
          py >= 18 && py < SCREEN_HEIGHT) {

        int bit = (dx * 16) / dw;

        display.drawPixel(
          px,
          py,
          (bits & (0x8000 >> min(15, bit)))
            ? SSD1306_WHITE
            : SSD1306_BLACK
        );
      }
    }
  }
}

// ============================================================
// SETUP
// ============================================================

void setup() {

  // Configure buttons with external pull-down resistors.
  pinMode(BTN_LEFT, INPUT);
  pinMode(BTN_RIGHT, INPUT);
  pinMode(BTN_TURBO, INPUT);

  // Initialize the OLED display.
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for (;;);
  }

  // Initialize random number generation.
  randomSeed(analogRead(A0));

  // Display the start screen.
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(25, 20);
  display.print("ARDUINO RACE");

  display.setCursor(16, 40);
  display.print("Press any button");

  display.display();

  // Wait until the player presses any button.
  while (!anyBtnPressed()) {
    delay(20);
  }

  delay(250);

  resetGame();
}

// ============================================================
// MAIN GAME LOOP
// ============================================================

void loop() {

  // ----------------------------------------------------------
  // GAME OVER SCREEN
  // ----------------------------------------------------------

  if (over) {

    display.clearDisplay();

    display.setTextSize(2);
    display.setCursor(10, 8);
    display.print("GAME OVER");

    display.setTextSize(1);

    display.setCursor(28, 28);
    display.print(rsn);

    display.setCursor(20, 40);
    display.print("Lap:");
    display.print(lap);

    display.print(" Spd:");
    display.print((int)spd);

    display.setCursor(14, 53);
    display.print("Press to restart");

    display.display();

    // Any button restarts the game.
    if (anyBtnPressed()) {
      delay(300);
      resetGame();
    }

    return;
  }

  // ----------------------------------------------------------
  // TURBO BOOST CONTROL
  // ----------------------------------------------------------

  bool curTurboBtn = (digitalRead(BTN_TURBO) == HIGH);

  // Toggle turbo only on a new button press.
  if (curTurboBtn && !prevTurboBtn &&
      (millis() - lastTurboToggle > 180)) {

    turbo = !turbo;
    lastTurboToggle = millis();
  }

  prevTurboBtn = curTurboBtn;

  // ----------------------------------------------------------
  // PLAYER STEERING
  // ----------------------------------------------------------

  // Steering becomes more responsive during turbo mode.
  float turnStep = turbo ? 3.8 : 3.1;

  if (digitalRead(BTN_LEFT) == HIGH) {

    bikeX -= turnStep;
    tilt += (-1.0 - tilt) * 0.65;

  } else if (digitalRead(BTN_RIGHT) == HIGH) {

    bikeX += turnStep;
    tilt += (1.0 - tilt) * 0.65;

  } else {

    // Gradually return the motorcycle to its upright position.
    tilt *= 0.52;
  }

  // Keep the motorcycle inside the display boundaries.
  bikeX = constrain(bikeX, 10.0, 118.0);

  // ----------------------------------------------------------
  // DYNAMIC ROAD GENERATION
  // ----------------------------------------------------------

  if (millis() >= tCrv) {

    if (!strt) {

      // Return to a straight road.
      tgt = 0.0;
      strt = true;

      tCrv = millis() + random(1400, 2500);

    } else {

      // Generate a random left or right turn.
      tgt = (random(0, 2) ? 1 : -1) *
            (random(9, 23) / 10.0);

      strt = false;

      tCrv = millis() + random(1300, 2300);
    }
  }

  // Smoothly interpolate the current road curve.
  crv += (tgt - crv) *
         (strt ? 0.032 : 0.026) *
         (turbo ? 1.25 : 1.0);

  // ----------------------------------------------------------
  // SPEED AND TURBO PHYSICS
  // ----------------------------------------------------------

  if (turbo) {

    // Accelerate while turbo is active.
    spd += 2.6;

    if (spd > 240.0) {
      spd = 240.0;
    }

  } else {

    // Return to normal cruising speed.
    if (spd > 165.0) {
      spd -= 1.5;

    } else if (spd < 165.0) {
      spd += 0.09;
    }
  }

  // Turbo increases the effective game speed.
  float effSpd = turbo ? (spd * 1.45) : spd;

  // ----------------------------------------------------------
  // DISTANCE AND LAP COUNTER
  // ----------------------------------------------------------

  ph += 0.08 + effSpd / 650.0;

  dist += (unsigned long)(effSpd / 16.0) +
          (turbo ? 3 : 1);

  // A new lap is counted every 500 distance units.
  lap = 1 + (dist / 500);

  // ----------------------------------------------------------
  // OFF-ROAD COLLISION DETECTION
  // ----------------------------------------------------------

  if (abs((bikeX - rCX(0.88)) / rHW(0.88)) > 1.08) {

    over = true;
    rsn = "OFF ROAD!";
  }

  // ----------------------------------------------------------
  // TRAFFIC SPAWNING
  // ----------------------------------------------------------

  // Traffic appears more frequently at higher speeds.
  unsigned long gap =
    (unsigned long)max(240.0, 1320.0 - effSpd * 4.8);

  if (millis() - tSpn > gap) {

    // Find an available traffic slot.
    for (int i = 0; i < 3; i++) {

      if (!cars[i].on) {

        cars[i].on = true;
        cars[i].z = 0.0;

        // Randomly select one of three traffic lanes.
        int ln = random(0, 3);

        cars[i].ln =
          (ln == 0) ? -0.65 :
          ((ln == 1) ? 0.0 : 0.65);

        tSpn = millis();

        break;
      }
    }
  }

  // ----------------------------------------------------------
  // DISPLAY: HUD
  // ----------------------------------------------------------

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Show the current lap.
  display.setCursor(2, 2);
  display.print("Lap ");
  display.print(lap);

  // Show turbo status.
  if (turbo) {
    display.print(" TURBO");
  }

  // Show current speed.
  int sI = (int)spd;

  display.setCursor(sI >= 100 ? 74 : 80, 2);
  display.print(sI);
  display.print(" km/h");

  // ----------------------------------------------------------
  // DISPLAY: RACING TRACK
  // ----------------------------------------------------------

  // Draw the game area background.
  display.fillRect(
    0, 18,
    SCREEN_WIDTH,
    SCREEN_HEIGHT - 18,
    SSD1306_WHITE
  );

  // Render the road row by row to create perspective.
  for (int y = 18; y < SCREEN_HEIGHT; y += 2) {

    float z = (y - 18) / 45.0;

    float cx = rCX(z);
    float hw = rHW(z);
    float hf = 1.0 - z * 0.75;

    int l = cx - hw;
    int r = cx + hw;

    // Draw the road surface.
    if (r > l) {
      display.fillRect(l, y, r - l, 2, SSD1306_BLACK);
    }

    // Draw the road boundaries.
    if (l > 0 && l < SCREEN_WIDTH) {
      display.drawPixel(l, y, SSD1306_WHITE);
    }

    if (r >= 0 && r < SCREEN_WIDTH) {
      display.drawPixel(r, y, SSD1306_WHITE);
    }

    // Animate the scenery along both sides of the road.
    int lw = (sin(z * 6.0 + ph) * 8.0 + 14.0) * hf;
    int rw = (cos(z * 5.0 - ph) * 8.0 + 14.0) * hf;

    if (lw > 0 && l > 0) {
      display.fillRect(
        max(0, l - lw),
        y,
        l - max(0, l - lw),
        2,
        SSD1306_WHITE
      );
    }

    if (rw > 0 && r < SCREEN_WIDTH - 1) {
      display.fillRect(
        r,
        y,
        min(SCREEN_WIDTH - 1, r + rw) - r,
        2,
        SSD1306_WHITE
      );
    }

    // Draw animated center road markings.
    if (abs((int)(z * 10.0 - ph * 3.0)) % 2 == 0) {

      int sw = max(1, (int)(z * 3.0));

      display.fillRect(
        (int)cx - sw / 2,
        y,
        sw,
        2,
        SSD1306_WHITE
      );
    }
  }

  // ----------------------------------------------------------
  // DISPLAY: TRAFFIC CARS
  // ----------------------------------------------------------

  // Calculate traffic movement based on effective speed.
  float dz = 0.012 + effSpd / 3200.0;

  for (int i = 0; i < 3; i++) {

    if (cars[i].on) {

      // Move the car closer to the player.
      cars[i].z += dz * (0.45 + cars[i].z * 1.45);

      // Remove cars after they pass the player.
      if (cars[i].z > 1.15) {
        cars[i].on = false;
        continue;
      }

      float z = cars[i].z;
      float sc = 0.28 + z * 1.15;

      int y = 18 + z * 45.0;
      int x = rCX(z) + cars[i].ln * rHW(z);

      // Draw the perspective-scaled traffic car.
      spr(carBmp, 12, x, y, sc, 0);

      // Check for collision with the player's motorcycle.
      if (z > 0.78 && z < 0.98 &&
          abs(x - (int)bikeX) <
          (max(3, (int)(7.0 * sc)) + 4)) {

        over = true;
        rsn = "HIT CAR!";
      }
    }
  }

  // ----------------------------------------------------------
  // DISPLAY: PLAYER MOTORCYCLE
  // ----------------------------------------------------------

  int mY = 18 + 0.89 * 45.0;

  // Convert steering tilt into a sprite displacement.
  int sk = tilt * 3.5;

  // Draw the motorcycle body.
  display.fillRoundRect(
    (int)bikeX - 8 + sk / 2,
    mY - 12,
    16,
    15,
    3,
    SSD1306_BLACK
  );

  // Draw the motorcycle sprite.
  spr(motoBmp, 16, (int)bikeX, mY + 1, 1.05, sk);

  // Draw a small visual effect when turbo is active.
  if (turbo) {

    display.fillTriangle(
      (int)bikeX - 3, mY + 4,
      (int)bikeX + 3, mY + 4,
      (int)bikeX, mY + 9,
      SSD1306_WHITE
    );
  }

  // ----------------------------------------------------------
  // UPDATE DISPLAY
  // ----------------------------------------------------------

  display.display();

  // Limit the game loop update rate.
  delay(20);
}

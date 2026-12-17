#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ============================================================
// 3D AIRCRAFT ARCADE
// Arduino Uno / Nano + 128x64 SSD1306 I2C OLED
//
// Controls:
//   D3 - turn left
//   D2 - turn right
//
// Both buttons use INPUT_PULLUP and connect the input pin
// to GND when pressed.
// ============================================================


// ------------------------- OLED ------------------------------

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDRESS  0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);


// ------------------------- BUTTONS ---------------------------

#define BTN_RIGHT 2
#define BTN_LEFT  3


// ---------------------- GAME SETTINGS ------------------------

#define OBSTACLE_COUNT 12

const float PLAYER_SPEED = 4.0f;
const float MAX_PLAYER_X = 5.0f;

const float BASE_SPEED = 5.0f;
const float SPEED_INCREMENT = 0.15f;
const float MAX_SPEED = 15.0f;

const float SPAWN_DISTANCE = 42.0f;
const float COLLISION_DISTANCE = 1.0f;


// ------------------------- OBSTACLES -------------------------

// Each obstacle is positioned in the game's 3D-style world.
// x/y define its lateral and vertical position; z is its
// distance from the player.
struct Obstacle {
  float x;
  float y;
  float z;
  float height;
  bool active;
};

Obstacle obstacles[OBSTACLE_COUNT];


// -------------------------- PLAYER ---------------------------

float playerX = 0.0f;
float playerY = 0.0f;

// bank controls the aircraft's visible roll while turning.
// yaw adds a small sideways visual offset to the aircraft.
float bank = 0.0f;
float targetBank = 0.0f;
float yaw = 0.0f;

float flightSpeed = BASE_SPEED;


// --------------------------- PORTAL --------------------------

bool portalActive = false;
bool portalSpawned = false;
bool portalEntered = false;
bool portalFinished = false;

float portalX = 0.0f;
float portalZ = 45.0f;
float portalRotation = 0.0f;

unsigned long gameStartTime = 0;
unsigned long portalEnterTime = 0;


// ------------------------- GAME STATE ------------------------

int score = 0;
bool gameOver = false;

unsigned long previousTime = 0;


// ============================================================
// INPUT
// ============================================================

// INPUT_PULLUP makes a pressed button read LOW.
bool buttonPressed(int pin) {
  return digitalRead(pin) == LOW;
}


// ============================================================
// OBSTACLE MANAGEMENT
// ============================================================

// Place an obstacle at a chosen distance. Its horizontal
// position is randomized around the player's current position.
void spawnObstacle(int index, float zPosition) {
  obstacles[index].x = constrain(
    playerX + random(-80, 81) / 10.0f,
    -13.0f,
    13.0f
  );

  obstacles[index].y = -0.45f;
  obstacles[index].height = random(8, 13) / 10.0f;
  obstacles[index].z = zPosition;
  obstacles[index].active = true;
}


// ============================================================
// GAME INITIALIZATION
// ============================================================

// Reset the player, score, portal state, and obstacle field.
// Called at startup and when restarting after a crash.
void startGame() {
  playerX = 0.0f;
  playerY = 0.0f;

  bank = 0.0f;
  targetBank = 0.0f;
  yaw = 0.0f;

  score = 0;
  flightSpeed = BASE_SPEED;

  gameOver = false;

  portalActive = false;
  portalSpawned = false;
  portalEntered = false;
  portalFinished = false;

  portalX = 0.0f;
  portalZ = 45.0f;
  portalRotation = 0.0f;

  // Distribute the initial obstacles along the flight path.
  for (int i = 0; i < OBSTACLE_COUNT; i++) {
    spawnObstacle(
      i,
      12.0f + i * (SPAWN_DISTANCE / OBSTACLE_COUNT)
    );
  }

  gameStartTime = millis();
  previousTime = millis();
}


// ============================================================
// PORTAL
// ============================================================

// Create the finish portal ahead of the aircraft.
void spawnPortal() {
  portalActive = true;
  portalSpawned = true;

  portalX = playerX;
  portalZ = 45.0f;
  portalRotation = 0.0f;
}


// ============================================================
// GAME UPDATE
// ============================================================

// Update movement, speed, obstacles, collision checks, and
// portal state. dt is elapsed time in seconds.
void updateGame(float dt) {
  if (gameOver || portalEntered) return;

  bool right = buttonPressed(BTN_RIGHT);
  bool left = buttonPressed(BTN_LEFT);

  float turn = 0.0f;

  if (right) turn += 1.0f;
  if (left) turn -= 1.0f;

  // Move horizontally and keep the aircraft inside the limits.
  playerX += turn * PLAYER_SPEED * dt;
  playerX = constrain(playerX, -MAX_PLAYER_X, MAX_PLAYER_X);

  // Smoothly tilt the aircraft into the turn.
  targetBank = turn * 30.0f;
  bank += (targetBank - bank) * 5.0f * dt;

  // Smooth yaw response gives the aircraft a subtle side shift.
  yaw += (turn * 18.0f - yaw) * 4.0f * dt;

  // Increase forward speed with the score, up to MAX_SPEED.
  flightSpeed = BASE_SPEED + score * SPEED_INCREMENT;
  if (flightSpeed > MAX_SPEED) {
    flightSpeed = MAX_SPEED;
  }

  // Spawn the portal 10 seconds after the game begins.
  if (!portalSpawned && millis() - gameStartTime >= 10000UL) {
    spawnPortal();
  }

  // Move obstacles toward the player and check for collisions.
  for (int i = 0; i < OBSTACLE_COUNT; i++) {
    if (!obstacles[i].active) continue;

    obstacles[i].z -= flightSpeed * dt;

    float dx = obstacles[i].x - playerX;
    float dy = obstacles[i].y - playerY;

    bool nearPlayer =
      obstacles[i].z < COLLISION_DISTANCE &&
      obstacles[i].z > -0.5f;

    bool horizontalCollision = fabs(dx) < 0.65f;
    bool verticalCollision = fabs(dy) < 0.9f;

    if (nearPlayer && horizontalCollision && verticalCollision) {
      gameOver = true;
      return;
    }

    // Once an obstacle passes the player, award a point and
    // recycle it at the far end of the obstacle stream.
    if (obstacles[i].z <= 0.0f) {
      score++;

      float farthest = 0.0f;
      for (int j = 0; j < OBSTACLE_COUNT; j++) {
        if (obstacles[j].z > farthest) {
          farthest = obstacles[j].z;
        }
      }

      spawnObstacle(
        i,
        farthest + SPAWN_DISTANCE / OBSTACLE_COUNT
      );
    }
  }

  // Move and rotate the portal as it approaches the aircraft.
  if (portalActive) {
    portalZ -= flightSpeed * dt;

    portalRotation += 100.0f * dt;
    if (portalRotation >= 360.0f) {
      portalRotation -= 360.0f;
    }

    float portalDx = portalX - playerX;

    // Entering the portal starts the victory animation.
    if (
      portalZ <= COLLISION_DISTANCE &&
      portalZ > -0.5f &&
      fabs(portalDx) < 1.3f
    ) {
      portalEntered = true;
      portalEnterTime = millis();
      portalRotation = 0.0f;
      return;
    }

    // If missed, remove the portal from the scene.
    if (portalZ <= -0.5f) {
      portalActive = false;
    }
  }
}


// ============================================================
// 3D-STYLE PROJECTION
// ============================================================

// Convert world-space X/Z coordinates to OLED screen X.
// Objects get larger as z approaches the player.
int projectX(float x, float z) {
  float scale = 150.0f / (z + 3.0f);
  return (int)(64.0f + x * scale);
}

// Convert world-space Y/Z coordinates to OLED screen Y.
int projectY(float y, float z) {
  float scale = 150.0f / (z + 3.0f);
  return (int)(38.0f - y * scale);
}


// ============================================================
// OBSTACLE RENDERING
// ============================================================

// Draw a column using a front face and a perspective side face.
void drawObstacle(Obstacle &o) {
  if (!o.active) return;
  if (o.z < 1.5f || o.z > 100.0f) return;

  float nearZ = o.z - 0.35f;
  float farZ = o.z + 0.35f;

  if (nearZ < 1.0f) nearZ = 1.0f;

  // Convert obstacle coordinates to player-relative coordinates.
  float relativeX = o.x - playerX;
  float relativeY = o.y - playerY;

  int nx1 = projectX(relativeX - 0.35f, nearZ);
  int nx2 = projectX(relativeX + 0.35f, nearZ);

  int nyTop = projectY(relativeY + o.height, nearZ);
  int nyBottom = projectY(relativeY, nearZ);

  int fx2 = projectX(relativeX + 0.35f, farZ);

  int fyTop = projectY(relativeY + o.height, farZ);
  int fyBottom = projectY(relativeY, farZ);

  // Skip columns that are completely outside the display.
  if (
    nx2 < -20 ||
    nx1 > SCREEN_WIDTH + 20 ||
    nyBottom < 0 ||
    nyTop > SCREEN_HEIGHT
  ) return;

  // Front face.
  display.fillRect(
    nx1,
    nyTop,
    max(1, nx2 - nx1),
    max(1, nyBottom - nyTop),
    SSD1306_WHITE
  );

  // Perspective side face.
  display.fillTriangle(
    nx2, nyTop,
    fx2, fyTop,
    fx2, fyBottom,
    SSD1306_WHITE
  );

  display.fillTriangle(
    nx2, nyTop,
    fx2, fyBottom,
    nx2, nyBottom,
    SSD1306_WHITE
  );

  // Black edge details add contrast to the monochrome column.
  display.drawLine(nx1, nyTop, nx1, nyBottom, SSD1306_BLACK);
  display.drawLine(nx1, nyTop, nx2, nyTop, SSD1306_BLACK);
  display.drawLine(nx2, nyTop, fx2, fyTop, SSD1306_BLACK);
}


// ============================================================
// AIRCRAFT RENDERING
// ============================================================

// Rotate a 2D point around the aircraft's screen-space center.
void rotatePoint(
  float x,
  float y,
  float angle,
  int &outX,
  int &outY
) {
  float c = cos(angle);
  float s = sin(angle);

  outX = (int)(64.0f + x * c - y * s);
  outY = (int)(51.0f + x * s + y * c);
}


// Draw the aircraft. extraRotation is used for the portal-entry
// animation; normal gameplay uses the current bank angle.
void drawAircraft(float extraRotation = 0.0f) {
  float angle = (bank + extraRotation) * PI / 180.0f;

  int lx, ly;
  int rx, ry;

  rotatePoint(-28, 0, angle, lx, ly);
  rotatePoint(28, 0, angle, rx, ry);

  // Main wings.
  display.drawLine(lx, ly, rx, ry, SSD1306_WHITE);

  int ltx, lty;
  int rtx, rty;

  rotatePoint(-31, -5, angle, ltx, lty);
  rotatePoint(31, -5, angle, rtx, rty);

  display.drawLine(lx, ly, ltx, lty, SSD1306_WHITE);
  display.drawLine(rx, ry, rtx, rty, SSD1306_WHITE);

  // Fuselage and nose.
  int noseX, noseY;
  int leftX, leftY;
  int rightX, rightY;
  int tailX, tailY;

  rotatePoint(0, -10, angle, noseX, noseY);
  rotatePoint(-4, 5, angle, leftX, leftY);
  rotatePoint(4, 5, angle, rightX, rightY);
  rotatePoint(0, 7, angle, tailX, tailY);

  // A small yaw offset makes turns feel more dynamic.
  int offset = (int)(yaw * 0.12f);

  display.fillTriangle(
    noseX + offset, noseY,
    leftX + offset, leftY,
    rightX + offset, rightY,
    SSD1306_WHITE
  );

  display.drawLine(
    leftX + offset, leftY,
    tailX + offset, tailY,
    SSD1306_WHITE
  );

  display.drawLine(
    rightX + offset, rightY,
    tailX + offset, tailY,
    SSD1306_WHITE
  );
}


// ============================================================
// PORTAL RENDERING
// ============================================================

// Draw the approaching portal with rotating marker points.
void drawPortal() {
  if (!portalActive) return;
  if (portalZ < 1.0f || portalZ > 100.0f) return;

  float relativeX = portalX - playerX;

  int px = projectX(relativeX, portalZ);
  int py = projectY(-0.1f, portalZ);

  float scale = 120.0f / (portalZ + 3.0f);

  int radius = constrain((int)(scale * 1.0f), 2, 28);

  display.drawCircle(px, py, radius, SSD1306_WHITE);

  if (radius > 3) {
    display.drawCircle(px, py, radius - 3, SSD1306_WHITE);
  }

  float angle = portalRotation * PI / 180.0f;

  for (int i = 0; i < 4; i++) {
    float a = angle + i * PI / 2.0f;

    int dx = (int)(cos(a) * radius);
    int dy = (int)(sin(a) * radius);

    display.drawPixel(px + dx, py + dy, SSD1306_WHITE);
  }

  display.drawPixel(px, py, SSD1306_WHITE);
}


// ============================================================
// HEADS-UP DISPLAY
// ============================================================

// Show the score, current speed, and a portal warning.
void drawHUD() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 2);
  display.print(F("SCORE: "));
  display.print(score);

  display.setCursor(91, 2);
  display.print(F("SPD:"));
  display.print((int)flightSpeed);

  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  if (portalActive && portalZ < 25.0f) {
    display.setCursor(35, 14);
    display.print(F("PORTAL!"));
  }
}


// ============================================================
// MAIN GAME RENDERING
// ============================================================

// Draw distant obstacles first, then the portal, aircraft, and HUD.
void drawGame() {
  display.clearDisplay();

  for (int z = 100; z >= 0; z--) {
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
      if (
        obstacles[i].active &&
        (int)obstacles[i].z == z
      ) {
        drawObstacle(obstacles[i]);
      }
    }
  }

  drawPortal();
  drawAircraft();
  drawHUD();

  display.display();
}


// ============================================================
// PORTAL-ENTRY ANIMATION
// ============================================================

// Spin the aircraft for three seconds after entering the portal.
void drawPortalAnimation(float dt) {
  display.clearDisplay();

  portalRotation += 720.0f * dt;
  if (portalRotation >= 360.0f) {
    portalRotation -= 360.0f;
  }

  drawAircraft(portalRotation);

  int radius = 8 + (int)(
    5.0f * sin(portalRotation * PI / 180.0f)
  );

  display.drawCircle(64, 33, radius, SSD1306_WHITE);
  display.drawCircle(64, 33, radius + 3, SSD1306_WHITE);

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(39, 3);
  display.print(F("PORTAL!"));

  display.display();
}


// ============================================================
// END SCREENS
// ============================================================

// Victory screen. It remains displayed after the game is complete.
void drawPortalFinished() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(16, 8);
  display.print(F("YOU WIN!"));

  display.drawLine(10, 32, 118, 32, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(28, 39);
  display.print(F("YOUR SCORE: "));
  display.print(score);

  display.setCursor(25, 53);
  display.print(F("CONGRATULATIONS!"));

  display.display();
}


// Crash screen. Either button restarts the game.
void drawCrashScreen() {
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);

  display.setCursor(22, 5);
  display.print(F("CRASH!"));

  display.drawLine(10, 28, 118, 28, SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(25, 35);
  display.print(F("FINAL SCORE: "));
  display.print(score);

  display.setCursor(4, 51);
  display.print(F("PRESS ANY BUTTON"));

  display.display();
}


// ============================================================
// ARDUINO SETUP
// ============================================================

void setup() {
  // Buttons are active LOW because the internal pull-up resistors
  // are enabled.
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_LEFT, INPUT_PULLUP);

  // Initialize I2C. If the OLED is unstable at 400 kHz,
  // try 100 kHz instead.
  Wire.begin();
  Wire.setClock(400000);

  // Initialize the SSD1306 display at the configured I2C address.
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    // Stop here if the display cannot be initialized.
    while (true) {
    }
  }

  display.clearDisplay();
  display.display();

  // Seed the random generator using an unconnected analog input.
  randomSeed(analogRead(A0));

  startGame();
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop() {
  // On crash, keep the crash screen visible until either
  // control button is pressed.
  if (gameOver) {
    drawCrashScreen();

    if (buttonPressed(BTN_RIGHT) || buttonPressed(BTN_LEFT)) {
      delay(250);  // Simple restart-button debounce.
      startGame();
    }

    return;
  }

  // Keep the victory screen static once the game is complete.
  if (portalFinished) {
    drawPortalFinished();
    return;
  }

  // Calculate frame time in seconds for frame-rate-independent motion.
  unsigned long currentTime = millis();

  float dt = (currentTime - previousTime) / 1000.0f;
  previousTime = currentTime;

  // Limit large time steps to avoid sudden jumps after a slow frame.
  if (dt > 0.03f) {
    dt = 0.03f;
  }

  // Run the portal-entry animation, then switch to the win screen.
  if (portalEntered) {
    drawPortalAnimation(dt);

    if (millis() - portalEnterTime >= 3000UL) {
      portalFinished = true;
    }

    return;
  }

  updateGame(dt);
  drawGame();
}

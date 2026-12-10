#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// -----------------------------------------------------------------------------
// Display and input configuration
// -----------------------------------------------------------------------------

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
#define TOUCH_PIN 2

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// -----------------------------------------------------------------------------
// Game layout and player configuration
// -----------------------------------------------------------------------------

const int8_t GROUND_Y = 56;
const int8_t CEILING_Y = 10;
const int8_t PLAYER_X = 20;
const int8_t PLAYER_SIZE = 11;

// Cube movement physics
const float GRAVITY_CUBE = 0.65;
const float JUMP_FORCE = -5.8;
const float AUTO_JUMP_FORCE = -6.2;

// Ship movement physics
const float GRAVITY_SHIP = 0.28;
const float THRUST_SHIP = -0.55;
const float MAX_SHIP_VY = 3.2;

// -----------------------------------------------------------------------------
// Game state and player variables
// -----------------------------------------------------------------------------

enum GameState {
  STATE_PLAY_CUBE,
  STATE_PLAY_SHIP,
  STATE_GAME_OVER
};

GameState gameState = STATE_PLAY_CUBE;

float playerY = GROUND_Y - PLAYER_SIZE;
float playerVy = 0;
bool onGround = true;

// Touch input state. The previous value is used to detect a new press.
bool touchCurrent = false;
bool touchPrev = false;
bool waitReleaseForRestart = false;

// -----------------------------------------------------------------------------
// Timing, score, and difficulty
// -----------------------------------------------------------------------------

unsigned long lastFrameTime = 0;
const unsigned long FRAME_INTERVAL = 25;

unsigned long gameStartTime = 0;
unsigned long score = 0;
uint8_t gameSpeed = 3;

// -----------------------------------------------------------------------------
// Obstacles
// -----------------------------------------------------------------------------

enum ObsType : uint8_t {
  OBS_NONE,
  OBS_SPIKE,
  OBS_BLOCK,
  OBS_CRYSTAL_TOP,
  OBS_CRYSTAL_BOT
};

struct Obstacle {
  int16_t x;
  int8_t y;
  uint8_t w;
  uint8_t h;
  ObsType type;
};

const uint8_t MAX_OBS = 16;
Obstacle obstacles[MAX_OBS];

int16_t spawnTimer = 0;
bool stairsAndFloorSpawned = false;

// -----------------------------------------------------------------------------
// Portal configuration
// -----------------------------------------------------------------------------

bool portalActive = false;
int16_t portalX = 140;

const int8_t PORTAL_Y = 20;
const uint8_t PORTAL_W = 10;
const uint8_t PORTAL_H = 36;

// -----------------------------------------------------------------------------
// Particle effects
// -----------------------------------------------------------------------------

struct Particle {
  int16_t x;
  int8_t y;
  int8_t vx;
  int8_t vy;
  uint8_t life;
};

const uint8_t MAX_PARTICLES = 18;
Particle particles[MAX_PARTICLES];

// Function declarations
void resetGame();
void updateGame();
void drawGame();


// =============================================================================
// SETUP
// =============================================================================

void setup() {
  // Configure the touch sensor input.
  pinMode(TOUCH_PIN, INPUT);

  // Initialize the OLED display. Stop here if initialization fails.
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for (;;) {
    }
  }

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Use an unconnected analog pin to initialize the random number generator.
  randomSeed(analogRead(A0));

  resetGame();
}


// =============================================================================
// MAIN LOOP
// =============================================================================

void loop() {
  unsigned long now = millis();

  // Run the game at a fixed frame interval.
  if (now - lastFrameTime >= FRAME_INTERVAL) {
    lastFrameTime = now;

    // Read the touch sensor and preserve its previous state.
    touchPrev = touchCurrent;
    touchCurrent = (digitalRead(TOUCH_PIN) == HIGH);

    updateGame();
    drawGame();
  }
}


// =============================================================================
// GAME INITIALIZATION
// =============================================================================

void resetGame() {
  gameState = STATE_PLAY_CUBE;

  // Reset the player's position and movement.
  playerY = GROUND_Y - PLAYER_SIZE;
  playerVy = 0;
  onGround = true;

  // Clear all active obstacles and particles.
  for (uint8_t i = 0; i < MAX_OBS; i++) {
    obstacles[i].type = OBS_NONE;
  }

  for (uint8_t i = 0; i < MAX_PARTICLES; i++) {
    particles[i].life = 0;
  }

  // Reset the portal and obstacle sequence.
  portalActive = false;
  portalX = 140;
  stairsAndFloorSpawned = false;
  spawnTimer = 10;

  // Reset score, speed, and the game timer.
  score = 0;
  gameSpeed = 3;
  gameStartTime = millis();
}


// =============================================================================
// OBSTACLE GENERATION
// =============================================================================

// Add an obstacle to the first available slot in the obstacle array.
void addObstacle(int16_t x, int8_t y, uint8_t w, uint8_t h, ObsType type) {
  for (uint8_t i = 0; i < MAX_OBS; i++) {
    if (obstacles[i].type == OBS_NONE) {
      obstacles[i] = {x, y, w, h, type};
      return;
    }
  }
}


// Spawn a five-step staircase followed by an elevated platform and a spike.
void spawnStairsAndSecondFloor() {
  // Staircase block heights: small, medium, tall, medium, small.
  const uint8_t heights[5] = {6, 12, 18, 12, 6};
  const uint8_t blockW = 12;
  int16_t startX = SCREEN_WIDTH + 4;

  for (uint8_t i = 0; i < 5; i++) {
    addObstacle(
      startX + i * (blockW + 1),
      GROUND_Y - heights[i],
      blockW,
      heights[i],
      OBS_BLOCK
    );
  }

  // Add a raised platform immediately after the staircase.
  const uint8_t floorH = 24;
  const uint8_t floorW = 48;
  int16_t floorX = startX + 5 * (blockW + 1) + 4;
  int8_t floorY = GROUND_Y - floorH;

  addObstacle(floorX, floorY, floorW, floorH, OBS_BLOCK);

  // Place a spike on top of the raised platform.
  addObstacle(floorX + 22, floorY - 7, 7, 7, OBS_SPIKE);

  spawnTimer = 32;
}


// Select and spawn a random obstacle pattern during cube gameplay.
void spawnObstaclePattern() {
  uint8_t r = random(0, 100);

  // Spawn the staircase sequence once, after the opening section.
  if (!stairsAndFloorSpawned && (millis() - gameStartTime > 2200)) {
    spawnStairsAndSecondFloor();
    stairsAndFloorSpawned = true;
    return;
  }

  if (r < 28) {
    // Single spike.
    addObstacle(SCREEN_WIDTH + 3, GROUND_Y - 8, 8, 8, OBS_SPIKE);
    spawnTimer = random(17, 26);

  } else if (r < 50) {
    // Two consecutive spikes.
    addObstacle(SCREEN_WIDTH + 3, GROUND_Y - 8, 8, 8, OBS_SPIKE);
    addObstacle(SCREEN_WIDTH + 11, GROUND_Y - 8, 8, 8, OBS_SPIKE);
    spawnTimer = random(22, 31);

  } else if (r < 75) {
    // A block with a randomly selected height.
    uint8_t h = (random(0, 2) == 0) ? 8 : 14;
    addObstacle(SCREEN_WIDTH + 3, GROUND_Y - h, 15, h, OBS_BLOCK);
    spawnTimer = random(20, 28);

  } else {
    // A block followed by a spike.
    addObstacle(SCREEN_WIDTH + 3, GROUND_Y - 10, 15, 10, OBS_BLOCK);
    addObstacle(SCREEN_WIDTH + 25, GROUND_Y - 8, 8, 8, OBS_SPIKE);
    spawnTimer = random(26, 35);
  }
}


// Spawn a crystal obstacle near either the ceiling or the ground.
void spawnCrystal() {
  bool top = (random(0, 2) == 0);
  uint8_t h = random(10, 22);
  uint8_t w = 10;

  if (top) {
    addObstacle(SCREEN_WIDTH + 4, CEILING_Y, w, h, OBS_CRYSTAL_TOP);
  } else {
    addObstacle(SCREEN_WIDTH + 4, GROUND_Y - h, w, h, OBS_CRYSTAL_BOT);
  }

  spawnTimer = random(16, 28);
}


// =============================================================================
// PARTICLE EFFECTS
// =============================================================================

// Add a particle to the first available slot in the particle array.
void addParticle(int16_t x, int8_t y, int8_t vx, int8_t vy, uint8_t life) {
  for (uint8_t i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life == 0) {
      particles[i] = {x, y, vx, vy, life};
      return;
    }
  }
}


// Move active particles and decrease their remaining lifetime.
void updateParticles() {
  for (uint8_t i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life > 0) {
      particles[i].x += particles[i].vx;
      particles[i].y += particles[i].vy;
      particles[i].life--;
    }
  }
}


// =============================================================================
// GAME STATE UPDATE
// =============================================================================

// Switch to the game-over state and prevent an immediate accidental restart.
void triggerGameOver() {
  gameState = STATE_GAME_OVER;
  waitReleaseForRestart = touchCurrent;
}


void updateGame() {
  // Handle restart input while the game-over screen is active.
  if (gameState == STATE_GAME_OVER) {
    if (waitReleaseForRestart) {
      if (!touchCurrent) {
        waitReleaseForRestart = false;
      }
    } else if (touchCurrent && !touchPrev) {
      resetGame();
    }

    return;
  }

  score++;
  updateParticles();

  // ---------------------------------------------------------------------------
  // CUBE MODE
  // ---------------------------------------------------------------------------

  if (gameState == STATE_PLAY_CUBE) {
    bool justTouched = (touchCurrent && !touchPrev);

    // Jump when the player presses the touch sensor while on the ground.
    // Holding the sensor uses the slightly stronger automatic-jump force.
    if (onGround) {
      if (justTouched) {
        playerVy = JUMP_FORCE;
        onGround = false;
      } else if (touchCurrent) {
        playerVy = AUTO_JUMP_FORCE;
        onGround = false;
      }
    }

    // Apply gravity and update the player's vertical position.
    playerVy += GRAVITY_CUBE;
    float prevY = playerY;
    playerY += playerVy;
    onGround = false;

    // Keep the player on the ground when landing.
    if (playerY + PLAYER_SIZE >= GROUND_Y) {
      playerY = GROUND_Y - PLAYER_SIZE;
      playerVy = 0;
      onGround = true;
    }

    // Generate obstacles for the first 10 seconds.
    if (millis() - gameStartTime < 10000) {
      if (spawnTimer <= 0) {
        spawnObstaclePattern();
      } else {
        spawnTimer--;
      }
    } else if (!portalActive) {
      // Activate the portal after the cube section.
      portalActive = true;
      portalX = SCREEN_WIDTH + 10;
    }

    // Move obstacles and check for collisions with the player.
    for (uint8_t i = 0; i < MAX_OBS; i++) {
      if (obstacles[i].type == OBS_NONE) {
        continue;
      }

      obstacles[i].x -= gameSpeed;

      // Remove obstacles after they leave the screen.
      if (obstacles[i].x + obstacles[i].w < 0) {
        obstacles[i].type = OBS_NONE;
        continue;
      }

      int16_t ox = obstacles[i].x;
      int8_t oy = obstacles[i].y;
      uint8_t ow = obstacles[i].w;
      uint8_t oh = obstacles[i].h;

      // Check whether the player's bounding box overlaps the obstacle.
      if (PLAYER_X + PLAYER_SIZE > ox &&
          PLAYER_X < ox + ow &&
          playerY + PLAYER_SIZE > oy &&
          playerY < oy + oh) {

        if (obstacles[i].type == OBS_SPIKE) {
          triggerGameOver();
          return;
        }

        if (obstacles[i].type == OBS_BLOCK) {
          // A block can be landed on if the player was above it while falling.
          if (prevY + PLAYER_SIZE <= oy + 5 && playerVy >= 0) {
            playerY = oy - PLAYER_SIZE;
            playerVy = 0;
            onGround = true;
          } else {
            triggerGameOver();
            return;
          }
        }
      }
    }

    // Move the portal toward the player and emit occasional particles.
    if (portalActive) {
      portalX -= gameSpeed;

      if (random(0, 2) == 0) {
        addParticle(
          portalX + random(0, PORTAL_W),
          PORTAL_Y + random(2, PORTAL_H - 2),
          random(-3, 0),
          random(-1, 2),
          random(8, 15)
        );
      }

      // Entering the portal switches the game from cube mode to ship mode.
      if (PLAYER_X + PLAYER_SIZE >= portalX &&
          PLAYER_X <= portalX + PORTAL_W &&
          playerY + PLAYER_SIZE >= PORTAL_Y &&
          playerY <= PORTAL_Y + PORTAL_H) {

        gameState = STATE_PLAY_SHIP;
        portalActive = false;
        playerVy = 0;
        spawnTimer = 15;

        // Clear the cube-mode obstacles before starting the ship section.
        for (uint8_t i = 0; i < MAX_OBS; i++) {
          obstacles[i].type = OBS_NONE;
        }
      }
    }

  // ---------------------------------------------------------------------------
  // SHIP MODE
  // ---------------------------------------------------------------------------

  } else if (gameState == STATE_PLAY_SHIP) {
    // Holding the touch sensor applies upward thrust.
    if (touchCurrent) {
      playerVy += THRUST_SHIP;

      // Emit exhaust particles while the ship is thrusting.
      addParticle(
        PLAYER_X - 2,
        (int8_t)playerY + 5 + random(-1, 2),
        random(-4, -1),
        random(-1, 2),
        random(5, 10)
      );

    } else {
      // Gravity pulls the ship downward when the sensor is released.
      playerVy += GRAVITY_SHIP;

      // Add occasional particles even when the ship is not thrusting.
      if (random(0, 3) == 0) {
        addParticle(PLAYER_X - 2, (int8_t)playerY + 5, -2, 0, 5);
      }
    }

    // Limit vertical speed so the ship remains controllable.
    if (playerVy > MAX_SHIP_VY) {
      playerVy = MAX_SHIP_VY;
    }

    if (playerVy < -MAX_SHIP_VY) {
      playerVy = -MAX_SHIP_VY;
    }

    playerY += playerVy;

    // Keep the ship inside the playable area.
    if (playerY < CEILING_Y) {
      playerY = CEILING_Y;
      playerVy = 0;
    }

    if (playerY + PLAYER_SIZE > GROUND_Y) {
      playerY = GROUND_Y - PLAYER_SIZE;
      playerVy = 0;
    }

    // Spawn crystals at regular intervals.
    if (spawnTimer <= 0) {
      spawnCrystal();
    } else {
      spawnTimer--;
    }

    // Move crystals and check for collisions.
    for (uint8_t i = 0; i < MAX_OBS; i++) {
      if (obstacles[i].type == OBS_NONE) {
        continue;
      }

      obstacles[i].x -= gameSpeed;

      // Remove crystals after they leave the screen.
      if (obstacles[i].x + obstacles[i].w < 0) {
        obstacles[i].type = OBS_NONE;
        continue;
      }

      // Use a slightly smaller collision area around the ship.
      if (PLAYER_X + 13 > obstacles[i].x + 2 &&
          PLAYER_X < obstacles[i].x + obstacles[i].w - 2 &&
          playerY + PLAYER_SIZE > obstacles[i].y + 1 &&
          playerY < obstacles[i].y + obstacles[i].h - 1) {

        triggerGameOver();
        return;
      }
    }
  }
}


// =============================================================================
// DISPLAY RENDERING
// =============================================================================

void drawGame() {
  display.clearDisplay();

  // Draw the score and current game mode.
  display.setCursor(2, 1);
  display.print(F("SCORE:"));
  display.print(score / 4);

  display.setCursor(86, 1);

  if (gameState == STATE_PLAY_CUBE) {
    display.print(F("CUBE"));
  } else if (gameState == STATE_PLAY_SHIP) {
    display.print(F("SHIP"));
  }

  // Draw the ceiling and ground boundaries.
  display.drawFastHLine(0, CEILING_Y - 1, SCREEN_WIDTH, SSD1306_WHITE);
  display.drawFastHLine(0, GROUND_Y, SCREEN_WIDTH, SSD1306_WHITE);

  // Draw all active obstacles.
  for (uint8_t i = 0; i < MAX_OBS; i++) {
    if (obstacles[i].type == OBS_NONE) {
      continue;
    }

    int16_t x = obstacles[i].x;
    int8_t y = obstacles[i].y;
    uint8_t w = obstacles[i].w;
    uint8_t h = obstacles[i].h;

    if (obstacles[i].type == OBS_SPIKE) {
      display.fillTriangle(
        x, y + h,
        x + w / 2, y,
        x + w, y + h,
        SSD1306_WHITE
      );

    } else if (obstacles[i].type == OBS_BLOCK) {
      display.fillRect(x, y, w, h, SSD1306_WHITE);
      display.drawRect(x + 1, y + 1, w - 2, h - 2, SSD1306_BLACK);

    } else if (obstacles[i].type == OBS_CRYSTAL_TOP) {
      display.fillTriangle(
        x, y,
        x + w, y,
        x + w / 2, y + h,
        SSD1306_WHITE
      );

    } else if (obstacles[i].type == OBS_CRYSTAL_BOT) {
      display.fillTriangle(
        x, y + h,
        x + w, y + h,
        x + w / 2, y,
        SSD1306_WHITE
      );
    }
  }

  // Draw the portal while it is active.
  if (portalActive) {
    display.drawRoundRect(
      portalX, PORTAL_Y, PORTAL_W, PORTAL_H, 4, SSD1306_WHITE
    );

    display.drawRoundRect(
      portalX + 2,
      PORTAL_Y + 3,
      PORTAL_W - 4,
      PORTAL_H - 6,
      2,
      SSD1306_WHITE
    );
  }

  // Draw active particle effects.
  for (uint8_t i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life > 0) {
      display.drawPixel(particles[i].x, particles[i].y, SSD1306_WHITE);

      // Older particles are drawn slightly wider.
      if (particles[i].life > 6) {
        display.drawPixel(particles[i].x + 1, particles[i].y, SSD1306_WHITE);
      }
    }
  }

  int8_t py = (int8_t)playerY;

  // Draw the cube character during cube mode and on the relevant game-over screen.
  if (gameState == STATE_PLAY_CUBE ||
      (gameState == STATE_GAME_OVER && !portalActive)) {

    display.fillRect(PLAYER_X, py, PLAYER_SIZE, PLAYER_SIZE, SSD1306_WHITE);
    display.drawRect(
      PLAYER_X + 1, py + 1,
      PLAYER_SIZE - 2, PLAYER_SIZE - 2,
      SSD1306_BLACK
    );

    // Draw the cube's eyes and mouth.
    display.fillRect(PLAYER_X + 3, py + 3, 2, 2, SSD1306_BLACK);
    display.fillRect(PLAYER_X + 7, py + 3, 2, 2, SSD1306_BLACK);
    display.drawFastHLine(PLAYER_X + 3, py + 7, 5, SSD1306_BLACK);

  } else {
    // Draw the ship character.
    display.drawTriangle(
      PLAYER_X + 10, py + 3,
      PLAYER_X + 10, py + 9,
      PLAYER_X + 15, py + 6,
      SSD1306_WHITE
    );

    display.drawRect(PLAYER_X, py + 3, 10, 6, SSD1306_WHITE);
    display.drawFastHLine(PLAYER_X - 2, py + 4, 2, SSD1306_WHITE);
    display.drawFastHLine(PLAYER_X - 2, py + 7, 2, SSD1306_WHITE);
    display.fillRect(PLAYER_X + 3, py + 1, 5, 5, SSD1306_WHITE);
    display.drawPixel(PLAYER_X + 6, py + 2, SSD1306_BLACK);
  }

  // Display the game-over message and restart instruction.
  if (gameState == STATE_GAME_OVER) {
    display.fillRect(22, 18, 84, 28, SSD1306_BLACK);
    display.drawRect(22, 18, 84, 28, SSD1306_WHITE);

    display.setCursor(37, 23);
    display.print(F("GAME OVER"));

    display.setCursor(28, 34);
    display.print(F("TOUCH TO PLAY"));
  }

  // Send the completed frame to the OLED display.
  display.display();
}

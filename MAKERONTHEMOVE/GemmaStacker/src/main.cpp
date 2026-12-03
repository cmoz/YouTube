// Tower Stacker - one-touch game for Adafruit Gemma M0 + I2C SSD1306 OLED
// Wiring (Gemma M0 pads):
//   D1 / A0  -> touch pad (conductive fabric, thread or foil)
//   D0       -> OLED SDA
//   D2       -> OLED SCL
//   3Vo      -> OLED VCC
//   GND      -> OLED GND
// Do not touch the pad while the board powers up - it calibrates then.

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_FreeTouch.h>

// ---------- Settings ----------
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64     // change to 32 for a 128x32 OLED
#define OLED_ADDR      0x3C   // some screens use 0x3D

#define TOUCH_PIN      A0
#define TOUCH_MARGIN   150    // raise if it triggers on its own, lower if it misses taps

#define BLOCK_H        6      // height of each block in pixels
#define HUD_H          12     // space at the top for the score
#define MAX_ROWS       32
#define FRAME_MS       16     // about 60 frames per second

#define START_SPEED    1.0f
#define SPEED_STEP     0.1f   // speed added per block placed
#define MAX_SPEED      3.5f

// ---------- Objects ----------
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_FreeTouch touch(TOUCH_PIN, OVERSAMPLE_4, RESISTOR_50K, FREQ_MODE_NONE);

// ---------- Game state ----------
enum State { TITLE, PLAYING, GAME_OVER };
State state = TITLE;

int16_t W, H;                 // screen size after rotation
int16_t visibleRows;          // how many blocks fit on screen
int16_t rowX[MAX_ROWS];       // left edge of each stacked block
int16_t rowW[MAX_ROWS];       // width of each stacked block
int16_t rowCount;

float   blockX;               // moving block position
float   speed;
int8_t  dir;
int16_t blockW;

uint16_t score = 0;
uint16_t best = 0;

uint16_t touchBaseline = 0;
bool     lastTouched = false;

unsigned long lastFrame = 0;
unsigned long perfectUntil = 0;
unsigned long gameOverAt = 0;

// ---------- Touch ----------
void calibrateTouch() {
  uint32_t sum = 0;
  for (int i = 0; i < 32; i++) {
    sum += touch.measure();
    delay(5);
  }
  touchBaseline = sum / 32;
}

// Returns true only on the moment the pad is first touched
bool tapped() {
  bool now = touch.measure() > touchBaseline + TOUCH_MARGIN;
  bool tap = now && !lastTouched;
  lastTouched = now;
  return tap;
}

// ---------- Helpers ----------
int16_t rowY(int16_t row) {
  return H - (row + 1) * BLOCK_H;
}

void centerText(const char *s, int16_t y, uint8_t size = 1) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((W - w) / 2, y);
  display.print(s);
}

// ---------- Game logic ----------
void resetGame() {
  rowCount = 1;
  rowW[0] = W * 2 / 3;
  rowX[0] = (W - rowW[0]) / 2;
  blockW = rowW[0];
  blockX = 0;
  dir = 1;
  speed = START_SPEED;
  score = 0;
  perfectUntil = 0;
}

void placeBlock() {
  int16_t top = rowCount - 1;
  int16_t bx = (int16_t)blockX;

  // Within 1 pixel counts as perfect - snap it so width is kept
  if (abs(bx - rowX[top]) <= 1) {
    bx = rowX[top];
    perfectUntil = millis() + 600;
  }

  int16_t left  = max(bx, rowX[top]);
  int16_t right = min((int16_t)(bx + blockW), (int16_t)(rowX[top] + rowW[top]));

  // Missed completely
  if (right <= left) {
    state = GAME_OVER;
    gameOverAt = millis();
    if (score > best) best = score;
    return;
  }

  // Keep only the overlapping part
  rowX[rowCount] = left;
  rowW[rowCount] = right - left;
  rowCount++;
  score++;
  blockW = right - left;

  // Stack reached the top - scroll everything down one row
  if (rowCount >= visibleRows) {
    for (int16_t i = 0; i < rowCount - 1; i++) {
      rowX[i] = rowX[i + 1];
      rowW[i] = rowW[i + 1];
    }
    rowCount--;
  }

  speed = min(START_SPEED + score * SPEED_STEP, MAX_SPEED);

  // Alternate the side the next block starts from
  if (score % 2 == 0) {
    blockX = 0;
    dir = 1;
  } else {
    blockX = W - blockW;
    dir = -1;
  }
}

void moveBlock() {
  blockX += speed * dir;
  if (blockX <= 0) {
    blockX = 0;
    dir = 1;
  }
  if (blockX + blockW >= W) {
    blockX = W - blockW;
    dir = -1;
  }
}

// ---------- Drawing ----------
void drawStack() {
  for (int16_t i = 0; i < rowCount; i++) {
    display.fillRect(rowX[i], rowY(i), rowW[i], BLOCK_H - 1, SSD1306_WHITE);
  }
}

void drawHud() {
  char buf[12];
  snprintf(buf, sizeof(buf), "%u", score);
  centerText(buf, 2);
  display.drawFastHLine(0, HUD_H - 2, W, SSD1306_WHITE);
}

void drawTitle() {
  display.clearDisplay();
  centerText("STACK", 20, 2);
  centerText("tap to", 60);
  centerText("start", 72);
  if (best > 0) {
    char buf[16];
    snprintf(buf, sizeof(buf), "best %u", best);
    centerText(buf, 100);
  }
  display.display();
}

void drawPlaying() {
  display.clearDisplay();
  drawHud();
  drawStack();
  display.fillRect((int16_t)blockX, rowY(rowCount), blockW, BLOCK_H - 1, SSD1306_WHITE);
  if (millis() < perfectUntil) {
    centerText("PERFECT", HUD_H + 4);
  }
  display.display();
}

void drawGameOver() {
  char buf[16];
  display.clearDisplay();
  drawStack();
  display.fillRect(0, 24, W, 52, SSD1306_BLACK);
  display.drawRect(0, 24, W, 52, SSD1306_WHITE);
  centerText("GAME", 28);
  centerText("OVER", 38);
  snprintf(buf, sizeof(buf), "score %u", score);
  centerText(buf, 52);
  snprintf(buf, sizeof(buf), "best %u", best);
  centerText(buf, 64);
  display.display();
}

// ---------- Setup / loop ----------
void setup() {
  Serial.begin(115200);
  Wire.begin();

   if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    while (true) delay(100);   // screen not found - check wiring and address
  }

  // Faster internal refresh so the OLED scan shows less on camera
  display.ssd1306_command(SSD1306_SETDISPLAYCLOCKDIV);  // 0xD5
  display.ssd1306_command(0xF0);                        // max oscillator, divide ratio 1

  display.setRotation(1);      // portrait so the tower grows upward

  display.setTextColor(SSD1306_WHITE);
  W = display.width();
  H = display.height();
  visibleRows = (H - HUD_H) / BLOCK_H;
  if (visibleRows > MAX_ROWS) visibleRows = MAX_ROWS;

  touch.begin();
  calibrateTouch();

  drawTitle();
}

void loop() {
  if (millis() - lastFrame < FRAME_MS) return;
  lastFrame = millis();

  bool tap = tapped();

  switch (state) {
    case TITLE:
      if (tap) {
        resetGame();
        state = PLAYING;
      } else {
        drawTitle();
      }
      break;

    case PLAYING:
      if (tap) placeBlock();
      if (state == PLAYING) {
        moveBlock();
        drawPlaying();
      }
      break;

    case GAME_OVER:
      drawGameOver();
      // Short pause so a late tap does not restart instantly
      if (tap && millis() - gameOverAt > 600) {
        resetGame();
        state = PLAYING;
      }
      break;
  }
}
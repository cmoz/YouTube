# Gemma Stacker

A one-touch tower stacking game for the Adafruit Gemma M0 and an I2C SSD1306 OLED (128x64, used in portrait).

## Wiring

| Gemma M0 pad | Connects to |
|---|---|
| D1 / A0 | Touch pad (conductive fabric, thread or foil) |
| D0 | OLED SDA |
| D2 | OLED SCL |
| 3Vo | OLED VCC |
| GND | OLED GND |

Don't touch the pad while the board powers up, because it calibrates then.

## How to play

Tap to start, then tap to drop each moving block onto the tower. Any overhang is cut off, so the blocks get narrower. A drop within 1 pixel counts as PERFECT and keeps the full width. The blocks speed up as you climb, and the game ends when you miss the tower.

## Upload

Open this folder in VS Code with PlatformIO and click Upload. The libraries listed in `platformio.ini` install automatically.

## Settings

Change these at the top of `src/main.cpp`:

- `TOUCH_MARGIN`: raise it if the pad triggers on its own, lower it if it misses taps
- `OLED_ADDR`: `0x3C` by default; some screens use `0x3D`
- `SCREEN_HEIGHT`: set to `32` for a 128x32 OLED

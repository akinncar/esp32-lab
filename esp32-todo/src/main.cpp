#include <Arduino.h>

// Press the BOOT button to change the color of the onboard RGB LED.

const int BUTTON = 0;  // BOOT button (reads LOW while pressed)

const uint8_t COLORS[][3] = {
  {0, 0, 0},   // off
  {40, 0, 0},  // red
  {0, 40, 0},  // green
  {0, 0, 40},  // blue
};
const int COLOR_COUNT = sizeof(COLORS) / sizeof(COLORS[0]);

int color = 0;

void showColor() {
  neopixelWrite(RGB_BUILTIN, COLORS[color][0], COLORS[color][1], COLORS[color][2]);
}

void setup() {
  pinMode(BUTTON, INPUT_PULLUP);
  showColor();
}

void loop() {
  if (digitalRead(BUTTON) == LOW) {
    color = (color + 1) % COLOR_COUNT;
    showColor();
    while (digitalRead(BUTTON) == LOW) delay(10);  // wait for release
    delay(50);                                     // debounce
  }
}

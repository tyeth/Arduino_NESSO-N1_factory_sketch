#include <M5GFX.h>
#include "animation_frames.h"
#include "arduino_nesso_n1.h"

M5GFX display;

const int DISPLAY_WIDTH = 240;
const int DISPLAY_HEIGHT = 135;

const uint16_t COLOR_TEAL = 0x0410;
const int ANIMATION_DELAY = 30;
const int ARDUINO_LOGO_TIME = 1000;
const int PRODUCT_LOGO_TIME = 2000;

const int COLS = 20;
const int ROWS = 1;
const int REGION_WIDTH = 12;
const int REGION_HEIGHT = 135;

enum State {
  IDLE,
  INTRO_LOGO,
  INTRO_PRODUCT_NAME,
  INTRO_TEXT,
  REVEAL_MODE_ARDUINO,
  REVEAL_ARDUINO_DONE,
  SHOW_FEATURES,
  COMPLETED
};

enum TouchEvent {
  NO_TOUCH,
  TOUCH_PRESS,
  TOUCH_RELEASE,
  TOUCH_HELD
};

State currentState = IDLE;
uint16_t* regionBuffer = nullptr;
bool revealedRegions[COLS][ROWS];
LGFX_Sprite sprite(&display);

bool lastTouchState = false;
int touchX = -1;
int touchY = -1;

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  display.setEpdMode(epd_mode_t::epd_fastest);

  regionBuffer = (uint16_t*)malloc(REGION_WIDTH * REGION_HEIGHT * 2);
  if (!regionBuffer) {
    Serial.println("Failed to allocate region buffer");
  }
  sprite.createSprite(240, 135);
  resetRevealedRegions();
}

void loop() {
  updateTouch();
  updateState();
}

void updateTouch(){
  TouchEvent touchEvent = readTouch();
  handleTouchEvent(touchEvent);
}

void updateState() {
  switch (currentState) {
    case IDLE:
      currentState = INTRO_LOGO;
      animateArduinoLogo();
      break;
      
    case INTRO_LOGO:
      drawNessoLogo();
      currentState = INTRO_PRODUCT_NAME;
      break;

    case INTRO_PRODUCT_NAME:
      delay(PRODUCT_LOGO_TIME);
      displayDragToRevealText();
      currentState = INTRO_TEXT;
      break;

    case REVEAL_MODE_ARDUINO:
      if (checkAllRevealed()) {
        resetRevealedRegions();
        currentState = REVEAL_ARDUINO_DONE;
      }
      break;
      
    case COMPLETED:
      currentState = IDLE;
      break;
  }
}

void resetRevealedRegions() {
  memset(revealedRegions, false, sizeof(revealedRegions));
}

TouchEvent readTouch() {
  lgfx::touch_point_t tp[3];
  int touchPoints = display.getTouchRaw(tp, 3);
  bool currentTouchState = touchPoints > 0;
  if (currentTouchState) {
    touchX = tp[0].y;
    touchY = 135 - tp[0].x;
  } else {
    touchX = touchY = -1;
  }
  TouchEvent event = NO_TOUCH;
  if (currentTouchState && !lastTouchState) {
    event = TOUCH_PRESS;
  } else if (!currentTouchState && lastTouchState) {
    event = TOUCH_RELEASE;
  } else if (currentTouchState) {
    event = TOUCH_HELD;
  }
  lastTouchState = currentTouchState;
  return event;
}

void animateArduinoLogo() {
  // First animation phase
  for (int i = 0; i <= 21; i++) {
    const image_info_t* frame = &frames[i];
    sprite.drawJpg(frame->data, frame->size, 0, 0);
    sprite.pushSprite(0, 0);
    delay(ANIMATION_DELAY);
  }
  delay(ARDUINO_LOGO_TIME);
  
  // Second animation phase
  for (int i = 21; i <= 43; i++) {
    const image_info_t* frame = &frames[i];
    sprite.drawJpg(frame->data, frame->size, 0, 0);
    sprite.pushSprite(0, 0);
    delay(ANIMATION_DELAY);
  }
}

void drawNessoLogo() {
  display.fillScreen(TFT_WHITE);
  sprite.drawJpg(nesso_n1_logo, sizeof(nesso_n1_logo), 0, 0);
  sprite.pushSprite(0, 0);
}

void displayDragToRevealText() {
  int centerX = 120, centerY = 67;
  display.fillScreen(TFT_WHITE);
  display.setTextColor(COLOR_TEAL);
  display.setTextSize(3);
  display.drawString("drag", centerX - 32, centerY - 48);
  display.drawString("to", centerX - 19, centerY - 10);
  display.drawString("reveal", centerX - 52, centerY + 24);
}

bool checkAllRevealed() {
  for (int c = 0; c < COLS; c++) {
    for (int r = 0; r < ROWS; r++) {
      if (!revealedRegions[c][r]) return false;
    }
  }
  return true;
}

void revealRegion(int col, int row) {
  if (col >= 0 && col < COLS && row >= 0 && row < ROWS && 
      !revealedRegions[col][row] && regionBuffer) {
    revealedRegions[col][row] = true;

    int x = col * REGION_WIDTH;
    int y = row * REGION_HEIGHT;
    
    sprite.readRect(x, y, REGION_WIDTH, REGION_HEIGHT, regionBuffer);
    display.pushImage(x, y, REGION_WIDTH, REGION_HEIGHT, regionBuffer);
  }
}

void displayFeatures() {
  display.fillScreen(TFT_WHITE);
  display.setTextColor(COLOR_TEAL);
  display.setTextSize(3);
  display.drawString("ESP32-C6", 4, 11);
  display.setTextSize(2);
  display.drawString("LoRa SX1262", 4, 43);
  display.drawString("IMU BMI270", 4, 64);
  display.drawString("Touch LCD 240x135px", 4, 85);
  // display.drawString("...and more on", 4, 92);
  display.drawString("arduino.cc/nesso-n1", 4, 109);
}

void handleTouchEvent(TouchEvent event) {
  switch (currentState) {
    case INTRO_TEXT:
      if (event == TOUCH_PRESS) {
        display.fillScreen(TFT_WHITE);
        const image_info_t* frame = &frames[21];
        sprite.drawJpg(frame->data, frame->size, 0, 0);
        currentState = REVEAL_MODE_ARDUINO;
      }
      break;
    case REVEAL_MODE_ARDUINO:
      if (event == TOUCH_HELD && touchX != -1) {
        int col = touchX / REGION_WIDTH;
        int row = touchY / REGION_HEIGHT;
        revealRegion(col, row);
      }
      break;
    case REVEAL_ARDUINO_DONE:
      if (event == TOUCH_RELEASE) {
        displayFeatures();
        currentState = SHOW_FEATURES;
      }
      break;
    case INTRO_PRODUCT_NAME:
      if (event == TOUCH_RELEASE) {
        displayDragToRevealText();
        currentState = INTRO_TEXT;
      }
      break;
    case SHOW_FEATURES:
      if (event == TOUCH_RELEASE) {
        currentState = COMPLETED;
      }
      break;
  }
}



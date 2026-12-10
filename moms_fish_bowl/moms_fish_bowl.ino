#include <TFT_eSPI.h>
#include <math.h>

#define SCREEN_W 240
#define SCREEN_H 240
#define EDGE_MARGIN 10

#define BL_PIN 4
#define BL_CHANNEL 7
#define BL_FREQ 5000
#define BL_RES 8
#define BL_PERCENT 75

#define FISH_COUNT 4
#define BUBBLE_COUNT 22
#define PLANT_COUNT 7

#define TARGET_FPS 30
#define FRAME_INTERVAL_MS (1000 / TARGET_FPS)

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);

struct Fish {
  float x;
  float y;
  float speedX;
  float speedY;
  float phase;
  uint16_t color;
  uint16_t finColor;
  int8_t direction;
  uint8_t size;
};

struct Bubble {
  float x;
  float y;
  float speed;
  float phase;
  uint16_t color;
  uint8_t radius;
};

struct Plant {
  int x;
  int height;
  float amplitude;
  float phase;
  uint16_t color;
  uint8_t segments;
};

Fish fish[FISH_COUNT];
Bubble bubbles[BUBBLE_COUNT];
Plant plants[PLANT_COUNT];

const int FISH_MIN_X = EDGE_MARGIN + 32;
const int FISH_MAX_X = SCREEN_W - EDGE_MARGIN - 32;
const int FISH_MIN_Y = EDGE_MARGIN + 22;
const int FISH_MAX_Y = SCREEN_H - EDGE_MARGIN - 22;

const uint16_t FISH_COLORS[FISH_COUNT] = {
  TFT_ORANGE, TFT_CYAN, TFT_MAGENTA, TFT_GREENYELLOW
};

const uint16_t FIN_COLORS[FISH_COUNT] = {
  TFT_GOLD, TFT_WHITE, TFT_PINK, TFT_GREEN
};

void initBacklight() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcAttach(BL_PIN, BL_FREQ, BL_RES);
#else
  ledcSetup(BL_CHANNEL, BL_FREQ, BL_RES);
  ledcAttachPin(BL_PIN, BL_CHANNEL);
#endif
  uint32_t duty = (uint32_t)BL_PERCENT * 255UL / 100UL;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWrite(BL_PIN, duty);
#else
  ledcWrite(BL_CHANNEL, duty);
#endif
}

void fillEllipse(TFT_eSprite &spr, int cx, int cy, int rx, int ry, uint16_t color) {
  if (rx <= 0 || ry <= 0) {
    return;
  }

  float ry2 = (float)ry * (float)ry;

  for (int dy = -ry; dy <= ry; dy++) {
    int py = cy + dy;
    if (py < 0 || py >= SCREEN_H) {
      continue;
    }

    float term = 1.0f - ((float)dy * (float)dy / ry2);
    if (term < 0.0f) {
      continue;
    }

    int dx = (int)((float)rx * sqrtf(term));
    int x = cx - dx;
    int w = dx * 2 + 1;

    if (x < 0) {
      w += x;
      x = 0;
    }
    if (x + w > SCREEN_W) {
      w = SCREEN_W - x;
    }
    if (w > 0) {
      spr.drawFastHLine(x, py, w, color);
    }
  }
}

void resetBubble(Bubble &b, bool spread) {
  b.radius = (uint8_t)random(1, 4);
  b.x = (float)random(EDGE_MARGIN + 5 + b.radius, SCREEN_W - EDGE_MARGIN - 5 - b.radius);
  if (spread) {
    b.y = (float)random(EDGE_MARGIN + 8, SCREEN_H - EDGE_MARGIN - 8);
  } else {
    b.y = (float)(SCREEN_H - EDGE_MARGIN - 2 - b.radius);
  }
  b.speed = (float)random(12, 42);
  b.phase = (float)random(0, 628) * 0.01f;
  b.color = random(2) ? TFT_CYAN : TFT_WHITE;
}

void initPlants() {
  for (int i = 0; i < PLANT_COUNT; i++) {
    plants[i].x = random(EDGE_MARGIN + 12, SCREEN_W - EDGE_MARGIN - 12);
    plants[i].height = random(32, 105);
    plants[i].amplitude = (float)random(2, 8);
    plants[i].phase = (float)random(0, 628) * 0.01f;
    plants[i].segments = (uint8_t)random(5, 10);
    plants[i].color = tft.color565(0, random(55, 120), random(18, 48));
  }
}

void initBubbles() {
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    resetBubble(bubbles[i], true);
  }
}

void initFish() {
  for (int i = 0; i < FISH_COUNT; i++) {
    fish[i].x = (float)random(FISH_MIN_X, FISH_MAX_X);
    fish[i].y = (float)random(FISH_MIN_Y, FISH_MAX_Y);
    fish[i].speedX = (float)random(18, 36);
    if (random(2) == 0) {
      fish[i].speedX = -fish[i].speedX;
    }
    fish[i].speedY = (float)random(-10, 11);
    if (fish[i].speedY > -3.0f && fish[i].speedY < 3.0f) {
      fish[i].speedY = fish[i].speedY < 0.0f ? -5.0f : 5.0f;
    }
    fish[i].phase = (float)random(0, 628) * 0.01f;
    fish[i].size = (uint8_t)random(10, 15);
    fish[i].color = FISH_COLORS[i];
    fish[i].finColor = FIN_COLORS[i];
    fish[i].direction = fish[i].speedX >= 0.0f ? 1 : -1;
  }
}

void updateFish(float dt, float t) {
  for (int i = 0; i < FISH_COUNT; i++) {
    float sway = sinf(t * 1.7f + fish[i].phase) * 7.0f;
    fish[i].x += fish[i].speedX * dt;
    fish[i].y += (fish[i].speedY + sway) * dt;

    if (fish[i].x < FISH_MIN_X) {
      fish[i].x = FISH_MIN_X;
      fish[i].speedX = fabsf(fish[i].speedX);
    } else if (fish[i].x > FISH_MAX_X) {
      fish[i].x = FISH_MAX_X;
      fish[i].speedX = -fabsf(fish[i].speedX);
    }

    if (fish[i].y < FISH_MIN_Y) {
      fish[i].y = FISH_MIN_Y;
      fish[i].speedY = fabsf(fish[i].speedY);
    } else if (fish[i].y > FISH_MAX_Y) {
      fish[i].y = FISH_MAX_Y;
      fish[i].speedY = -fabsf(fish[i].speedY);
    }

    fish[i].direction = fish[i].speedX >= 0.0f ? 1 : -1;
  }
}

void updateBubbles(float dt) {
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    bubbles[i].y -= bubbles[i].speed * dt;
    if (bubbles[i].y < (float)(EDGE_MARGIN + bubbles[i].radius + 1)) {
      resetBubble(bubbles[i], false);
    }
  }
}

void drawSeaweed() {
  const int baseY = SCREEN_H - EDGE_MARGIN - 1;

  for (int i = 0; i < PLANT_COUNT; i++) {
    float prevX = (float)plants[i].x;
    int prevY = baseY;

    for (int seg = 1; seg <= plants[i].segments; seg++) {
      float u = (float)seg / (float)plants[i].segments;
      int px = plants[i].x + (int)(sinf(u * 5.2f + plants[i].phase) * plants[i].amplitude * u);
      int py = baseY - (int)(u * (float)plants[i].height);

      canvas.drawLine((int)prevX, prevY, px, py, plants[i].color);
      canvas.drawLine((int)prevX + 1, prevY, px + 1, py, plants[i].color);

      prevX = (float)px;
      prevY = py;
    }
  }
}

void drawBubbles(float t) {
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    int bx = (int)(bubbles[i].x + sinf(t * 2.3f + bubbles[i].phase) * 2.0f);
    int by = (int)bubbles[i].y;

    canvas.fillCircle(bx, by, bubbles[i].radius, bubbles[i].color);
    if (bubbles[i].radius > 1) {
      canvas.drawPixel(bx - 1, by - 1, TFT_WHITE);
    }
  }
}

void drawFish(const Fish &f, float t) {
  int cx = (int)f.x;
  int cy = (int)f.y;
  int rx = f.size;
  int ry = max(4, (int)((float)f.size * 0.62f));
  int dir = f.direction;

  float wag = sinf(t * 8.0f + f.phase) * ((float)f.size * 0.4f);

  int tailRootX = cx - dir * (rx - 1);
  int tailTipX = cx - dir * (rx + f.size + 1);
  int tailHalf = ry + 2;
  int tailOffset = (int)wag;

  canvas.fillTriangle(
    tailRootX, cy,
    tailTipX, cy - tailHalf + tailOffset,
    tailTipX, cy + tailHalf + tailOffset,
    f.finColor
  );

  int dorsalX1 = cx - dir * (rx / 2);
  int dorsalX2 = cx + dir * (rx / 3);
  int dorsalTipX = cx - dir * (rx / 6);
  int dorsalTipY = cy - ry - f.size / 2;

  canvas.fillTriangle(
    dorsalX1, cy - ry + 1,
    dorsalX2, cy - ry + 1,
    dorsalTipX, dorsalTipY,
    f.finColor
  );

  fillEllipse(canvas, cx, cy, rx, ry, f.color);

  int eyeX = cx + dir * (rx * 2 / 3);
  int eyeY = cy - ry / 3;
  int eyeR = max(2, f.size / 7);

  canvas.fillCircle(eyeX, eyeY, eyeR, TFT_WHITE);
  canvas.fillCircle(eyeX + dir, eyeY, 1, TFT_BLACK);
}

void renderFrame(float t) {
  canvas.fillSprite(TFT_BLACK);
  drawSeaweed();
  drawBubbles(t);

  for (int i = 0; i < FISH_COUNT; i++) {
    drawFish(fish[i], t);
  }

  canvas.pushSprite(0, 0);
}

void setup() {
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);
  Serial.begin(115200);

  //initBacklight();

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  canvas.setColorDepth(16);
  bool spriteReady = canvas.createSprite(SCREEN_W, SCREEN_H) != nullptr;

  if (!spriteReady) {
    canvas.deleteSprite();
    canvas.setColorDepth(8);
    spriteReady = canvas.createSprite(SCREEN_W, SCREEN_H) != nullptr;
  }

  if (!spriteReady) {
    Serial.println("Sprite allocation failed.");
    while (true) {
      delay(1000);
    }
  }

  canvas.fillSprite(TFT_BLACK);

  randomSeed(micros());

  initPlants();
  initBubbles();
  initFish();

  canvas.pushSprite(0, 0);
}

void loop() {
  static uint32_t lastFrameMs = 0;
  uint32_t nowMs = millis();

  if (nowMs - lastFrameMs < FRAME_INTERVAL_MS) {
    delay(1);
    return;
  }

  float dt = (float)(nowMs - lastFrameMs) * 0.001f;
  lastFrameMs = nowMs;

  if (dt > 0.05f) {
    dt = 0.05f;
  }

  float t = (float)nowMs * 0.001f;

  updateFish(dt, t);
  updateBubbles(dt);
  renderFrame(t);
}

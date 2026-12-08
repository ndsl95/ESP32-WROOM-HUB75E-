/*
 * 全白 + 亮度分档扫描 —— 用来测「亮度 ↔ 电流」曲线，给选电源用
 *
 * 屏幕一直是纯白，每 6 秒切换一档亮度：255 → 200 → 150 → 100 → 60 → 循环
 * 串口 115200 会打印当前档位，可对着电流表记录
 *
 * 注意：可调电源的限流要放开（>3A），否则读到的是限流值
 */
#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

#define R1_PIN  25
#define G1_PIN  26
#define B1_PIN  27
#define R2_PIN  14
#define G2_PIN  12
#define B2_PIN  13
#define A_PIN   23
#define B_PIN   19
#define C_PIN   5
#define D_PIN   17
#define E_PIN   22
#define LAT_PIN 4
#define OE_PIN  15
#define CLK_PIN 16

static const uint8_t LEVELS[] = {255, 200, 150, 100, 60};
static const int N_LEVELS = sizeof(LEVELS) / sizeof(LEVELS[0]);

MatrixPanel_I2S_DMA *display = nullptr;
int idx = 0;
uint32_t tLevel = 0;

void applyLevel(int i) {
  uint8_t b = LEVELS[i];
  display->setBrightness8(b);            // 全白不变，只改亮度
  Serial.printf("[level] 亮度=%3d   预计电流≈%.2f A   （以实测为准）\n",
                b, 1.70 * b / 255.0);
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("== 全白 · 亮度分档扫描（每档 6 秒）==");

  HUB75_I2S_CFG::i2s_pins pins = {R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
                                  A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
                                  LAT_PIN, OE_PIN, CLK_PIN};
  HUB75_I2S_CFG mxconfig(64, 64, 1, pins);
  mxconfig.min_refresh_rate = 200;

  display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!display->begin()) {
    Serial.println("!! begin() 失败");
    while (true) delay(1000);
  }
  display->setRotation(2);

  display->fillScreenRGB888(255, 255, 255);  // 全白
  idx = 0;
  applyLevel(idx);
  tLevel = millis();
}

void loop() {
  if (millis() - tLevel >= 6000) {
    tLevel = millis();
    idx = (idx + 1) % N_LEVELS;
    applyLevel(idx);
  }
  delay(50);
}

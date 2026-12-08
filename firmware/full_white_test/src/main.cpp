/*
 * 全白 / 最高亮度 —— 用来量面板实际电流
 *
 * 用法：
 *   1. 可调电源限流先放到 10A（或关闭 OCP），否则读数只是限流值
 *   2. 烧录后屏上就是纯白，等 2 秒读数稳定再记
 *   3. 串口 115200 会每秒打印一行，方便对齐时间
 *
 * 参考：64x64 P3 全白满亮约 4–6 A @5V（不同屏体效率差异较大）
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

MatrixPanel_I2S_DMA *display = nullptr;

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("== 全白 / 最大亮度 电流测试 ==");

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

  display->setBrightness8(255);            // ★ 最高亮度
  display->fillScreenRGB888(255, 255, 255); // ★ 全白

  Serial.printf("[ok] 亮度=255 全白，刷新率=%d Hz\n", display->calculated_refresh_rate);
  Serial.println("[tip] 等 2 秒读数稳定后再记录；测完告诉我，我烧回测试固件");
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    Serial.printf("[white] 全白满亮运行中  ms=%lu\n", (unsigned long)millis());
  }
  delay(50);
}

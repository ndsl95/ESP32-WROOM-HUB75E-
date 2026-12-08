/*
 * ============================================================================
 *  GPIO 扫描器 —— 用来搞清楚「板子丝印上的 D1 / D2 … 到底是哪个 GPIO」
 *
 *  用法：
 *   1. 烧录后打开串口（115200）。
 *   2. 万用表打直流电压档，黑表笔接板子 GND，红表笔点住要确认的那个脚
 *      （比如丝印写着 D1 的排针）。没有万用表就用一颗 LED + 1k 电阻。
 *   3. 程序会一个脚一个脚地来回拉高拉低（约 1Hz），串口会打印
 *      "现在测试 GPIO n"。
 *   4. 当表笔点的那个脚电压开始 0V ↔ 3.3V 跳变时，串口上正在打印的
 *      那个 GPIO 号，就是 D1 对应的真实 GPIO。
 *
 *  安全说明：自动跳过 19/20（USB）、26-37（Flash/PSRAM）、43/44（UART0），
 *  这些脚乱动会把板子搞挂。其余脚驱动一下是安全的。
 * ============================================================================
 */
#include <Arduino.h>

// ESP32-S3 上适合引到排针的 GPIO（已剔除 USB / Flash / PSRAM / UART0）
static const int SCAN_PINS[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
    21, 38, 39, 40, 41, 42, 45, 46, 47, 48};
static const int SCAN_COUNT = sizeof(SCAN_PINS) / sizeof(SCAN_PINS[0]);

void setup() {
  Serial.begin(115200);
  delay(600);
  Serial.println();
  Serial.println("=================================================");
  Serial.println(" GPIO 扫描器：找出丝印 D1/D2… 对应的真实 GPIO");
  Serial.println(" 表笔点住要确认的脚，看电压什么时候开始跳变");
  Serial.println("=================================================");
  delay(1500);

  // 先把所有脚置为输入，避免上电前互相打架
  for (int i = 0; i < SCAN_COUNT; i++) {
    pinMode(SCAN_PINS[i], INPUT);
  }
}

void loop() {
  for (int i = 0; i < SCAN_COUNT; i++) {
    const int pin = SCAN_PINS[i];
    if (pin < 0) continue;

    Serial.printf(">>> 现在测试 GPIO %-2d   （探针点住要确认的脚，看电压是否跳动）\n", pin);

    pinMode(pin, OUTPUT);
    for (int k = 0; k < 4; k++) {
      digitalWrite(pin, HIGH);
      delay(300);
      digitalWrite(pin, LOW);
      delay(300);
    }
    pinMode(pin, INPUT);  // 测完立刻放空，避免和面板输入打架
    delay(400);
  }

  Serial.println("---- 一轮扫完，2 秒后重新开始 ----");
  delay(2000);
}

/*
 * ============================================================================
 *  P3 192x192mm (64x64) HUB75E 全彩点阵屏 —— ESP32-WROOM-32E（DOIT DevKit V1 30P）首次点亮测试
 *  库：ESP32-HUB75-MatrixPanel-DMA v3.x  (mrfaptastic, MIT)
 *  面板：64x64 像素 / P3 / 1/32 扫描 / 16pin HUB75E（LA LB LC LD LE + LAT）
 *
 *  上电顺序：先接 GND → 再接 5V → 最后插 HUB75 排线。
 *  首次测试请把电源限流设在 2A 左右，确认没有短路再放开。
 * ============================================================================
 */
#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

// ---------------- 面板参数 ----------------
#define PANEL_RES_X 64   // 单块面板宽（像素）
#define PANEL_RES_Y 64   // 单块面板高（像素）
#define PANEL_CHAIN 1    // 级联数量，只有一块就是 1

// ---------------- 引脚定义（ESP32-WROOM-32E / DOIT DevKit V1 30P） ----------------
// 这块板丝印上的 Dxx 就是 GPIOxx，所以：D25 = GPIO25
// 以下为库对 ESP32 的默认引脚（只有 LE 是自己选的 D22）
#define R1_PIN  25   // 面板 1  R1   → D25
#define G1_PIN  26   // 面板 2  G1   → D26
#define B1_PIN  27   // 面板 3  B1   → D27
#define R2_PIN  14   // 面板 5  R2   → D14
#define G2_PIN  12   // 面板 6  G2   → D12（strapping 脚，起不来就换 D18）
#define B2_PIN  13   // 面板 7  B2   → D13
#define A_PIN   23   // 面板 9  LA   → D23
#define B_PIN   19   // 面板 10 LB   → D19
#define C_PIN   5    // 面板 11 LC   → D5
#define D_PIN   17   // 面板 12 LD   → D17
#define E_PIN   22   // 面板 8  LE   → D22，1/32 扫描必须有，否则只亮一半/错行
#define LAT_PIN 4    // 面板 14 LAT  → D4
#define OE_PIN  15   // 面板 15 OE   → D15
#define CLK_PIN 16   // 面板 13 CLK  → D16

MatrixPanel_I2S_DMA *display = nullptr;

uint32_t fpsCount = 0;          // 这一秒画了多少帧
uint32_t fpsStamp = 0;          // 上次统计的时间点
char     fpsText[12] = "0.0 fps";  // 屏幕上显示的那行字（每帧重画，所以不会闪）

// 纯色测试：验证 R/G/B 三通道、供电能力和是否整屏均匀
static void showSolid(const char *name, uint8_t r, uint8_t g, uint8_t b, uint16_t holdMs) {
  Serial.printf("[solid] %s (%u,%u,%u)\n", name, r, g, b);
  display->fillScreenRGB888(r, g, b);
  display->flipDMABuffer();   // 双缓冲下必须 flip 才会显示
  delay(holdMs);
}

// 整屏重画：边框 + 四角 + 三行字 + fps + 跑动光点
// 每帧都完整重画，画面里任何元素都不会被 clearScreen 擦掉
static void redraw(int16_t dotX, int16_t dotY) {
  display->clearScreen();

  // 边框
  display->drawRect(0, 0, PANEL_RES_X, PANEL_RES_Y, display->color565(70, 70, 70));

  // 四角定位块：左上红 = (0,0)
  display->fillRect(1, 1, 7, 7, display->color565(255, 0, 0));
  display->fillRect(PANEL_RES_X - 8, 1, 7, 7, display->color565(0, 255, 0));
  display->fillRect(1, PANEL_RES_Y - 8, 7, 7, display->color565(0, 0, 255));
  display->fillRect(PANEL_RES_X - 8, PANEL_RES_Y - 8, 7, 7, display->color565(255, 255, 255));

  // 三行常驻文字
  display->setTextColor(display->color565(255, 255, 255));
  display->setCursor(3, 12);
  display->print("P3 64x64");

  display->setTextColor(display->color565(0, 255, 255));
  display->setCursor(3, 28);
  display->print("ESP32-32E");

  display->setTextColor(display->color565(255, 128, 0));
  display->setCursor(3, 44);
  display->print("HUB75E OK");

  // fps（每秒更新一次内容，但每帧都重画，所以一直亮着）
  display->setTextColor(display->color565(140, 140, 140));
  display->setCursor(10, 54);   // 往右让开左下角定位块
  display->print(fpsText);

  // 跑动的黄色光点
  display->fillRect(dotX - 2, dotY - 2, 5, 5, display->color565(255, 255, 0));
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("== P3 64x64 HUB75E + ESP32-WROOM-32E test ==");

  // ---------- 构造面板配置 ----------
  HUB75_I2S_CFG::i2s_pins pins = {
      R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
      A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
      LAT_PIN, OE_PIN, CLK_PIN};

  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN, pins);

  // 若屏幕出现花屏/乱码/颜色错乱，逐条打开下面两行试：
  // mxconfig.driver   = HUB75_I2S_CFG::FM6126A;   // 或 ICN2038S / FM6124 / MBI5124
  // mxconfig.clkphase = false;                    // 时钟相位反相

  mxconfig.double_buff = true;      // 双缓冲：画在后台缓冲，画完 flip，彻底消除撕裂/闪白
  mxconfig.min_refresh_rate = 200;  // 刷新率下限，越高越不闪

  display = new MatrixPanel_I2S_DMA(mxconfig);

  if (!display->begin()) {
    Serial.println("!! display->begin() 失败：检查引脚/接线");
    while (true) delay(1000);
  }
  Serial.println("display->begin() OK");
  display->setRotation(2);          // 整屏旋转 180°（文字、图形、坐标一起转）
  Serial.printf("[ok] 面板刷新率 = %d Hz, 空闲堆 = %u bytes\n",
                display->calculated_refresh_rate, ESP.getFreeHeap());

  // 先压低亮度，电流小、也不会晃眼
  display->setBrightness8(96);
  display->setTextWrap(false);

  // ---------- 自检：五色闪过 ----------
  showSolid("RED",   255, 0,   0,   700);
  showSolid("GREEN", 0,   255, 0,   700);
  showSolid("BLUE",  0,   0,   255, 700);
  showSolid("WHITE", 255, 255, 255, 700);
  showSolid("BLACK", 0,   0,   0,   400);

  // 自检完进入常驻画面
  fpsStamp = millis();
}

void loop() {
  // 光点沿边框跑：最直观地检查扫描方向、错行、撕裂
  static int16_t pos = 0;

  const int16_t perim = 2 * (PANEL_RES_X + PANEL_RES_Y) - 4;
  int16_t p = pos % perim;
  int16_t x, y;
  if (p < PANEL_RES_X) {                            // 上边
    x = p;                            y = 0;
  } else if (p < PANEL_RES_X + PANEL_RES_Y) {       // 右边
    x = PANEL_RES_X - 1;              y = p - PANEL_RES_X;
  } else if (p < 2 * PANEL_RES_X + PANEL_RES_Y) {   // 下边
    x = PANEL_RES_X - 1 - (p - PANEL_RES_X - PANEL_RES_Y);
    y = PANEL_RES_Y - 1;
  } else {                                          // 左边
    x = 0;
    y = PANEL_RES_Y - 1 - (p - 2 * PANEL_RES_X - PANEL_RES_Y);
  }

  redraw(x, y);
  display->flipDMABuffer();   // 把画好的这一帧推到屏幕

  // 每秒更新一次 fps 数字 + 打一行串口状态
  fpsCount++;
  uint32_t now = millis();
  if (now - fpsStamp >= 1000) {
    float fps = fpsCount * 1000.0f / (now - fpsStamp);
    fpsCount = 0;
    fpsStamp = now;
    snprintf(fpsText, sizeof(fpsText), "%.0f fps", fps);
    Serial.printf("[status] %4.1f fps  刷新率=%dHz  heap=%u\n",
                  fps, display->calculated_refresh_rate, ESP.getFreeHeap());
  }

  pos += 2;
  delay(16);
}



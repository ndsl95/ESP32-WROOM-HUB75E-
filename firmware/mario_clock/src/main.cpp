/*
 * ============================================================================
 *  马里奥风格 数字时钟 —— 64x64 HUB75E (P3 192x192mm) + ESP32-WROOM-32E
 *
 *  画面：深蓝夜空 + 两块木质告示牌（时 / 分）+ 左右云朵 + Mario + 草丛 + 砖地
 *  时间：假时间，开机从 16:10 起走（每分钟 +1）
 *        串口发 'm' 加一分钟，'h' 加一小时，'r' 复位到 16:10（演示用）
 *
 *  编译：firmware/mario_clock
 * ============================================================================
 */
#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

// ---------------- 面板 / 引脚 ----------------
#define PANEL_RES_X 64
#define PANEL_RES_Y 64
#define PANEL_CHAIN 1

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

// ---------------- 调色板 ----------------
static const uint8_t C_SKY[3]     = {36, 52, 168};
static const uint8_t C_BOARD_BD[3]= {88, 40, 12};
static const uint8_t C_BOARD[3]   = {204, 140, 80};
static const uint8_t C_BOARD_LT[3]= {232, 180, 116};
static const uint8_t C_NAIL[3]    = {120, 60, 20};
static const uint8_t C_DIGIT[3]   = {252, 246, 210};
static const uint8_t C_GREEN[3]   = {0, 156, 48};
static const uint8_t C_GREEN_D[3] = {0, 100, 32};
static const uint8_t C_GROUND[3]  = {176, 76, 44};
static const uint8_t C_GROUND_D[3]= {108, 36, 18};
static const uint8_t C_GROUND_L[3]= {236, 170, 104};
static const uint8_t C_RED[3]     = {216, 40, 0};
static const uint8_t C_SKIN[3]    = {252, 188, 140};
static const uint8_t C_BROWN[3]   = {140, 60, 20};
static const uint8_t C_BLACK[3]   = {24, 12, 8};
static const uint8_t C_YELLOW[3]  = {252, 196, 40};
static const uint8_t C_WHITE[3]   = {252, 252, 252};

// ---------------- 绘图小工具 ----------------
static inline void P(int x, int y, const uint8_t c[3]) {
  if (x >= 0 && x < PANEL_RES_X && y >= 0 && y < PANEL_RES_Y)
    display->drawPixelRGB888(x, y, c[0], c[1], c[2]);
}

static inline void R(int x0, int y0, int x1, int y1, const uint8_t c[3]) {
  if (x1 < x0 || y1 < y0) return;
  display->fillRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1, c[0], c[1], c[2]);
}

// ---------------- 3x5 点阵数字（放大 2 倍 → 6x10） ----------------
static const char *F35[10][5] = {
    {"###", "# #", "# #", "# #", "###"},  // 0
    {" # ", "## ", " # ", " # ", "###"},  // 1
    {"###", "  #", "###", "#  ", "###"},  // 2
    {"###", "  #", "###", "  #", "###"},  // 3
    {"# #", "# #", "###", "  #", "  #"},  // 4
    {"###", "#  ", "###", "  #", "###"},  // 5
    {"###", "#  ", "###", "# #", "###"},  // 6
    {"###", "  #", "  #", "  #", "  #"},  // 7
    {"###", "# #", "###", "# #", "###"},  // 8
    {"###", "# #", "###", "  #", "###"},  // 9
};

static void digit(int x, int y, int d, const uint8_t col[3]) {
  for (int j = 0; j < 5; j++) {
    for (int i = 0; i < 3; i++) {
      if (F35[d][j][i] == '#') {
        R(x + i * 2, y + j * 2, x + i * 2 + 1, y + j * 2 + 1, col);
      }
    }
  }
}

// ---------------- 木牌 ----------------
static void signBoard(int x0, int y0, int x1, int y1) {
  R(x0, y0, x1, y1, C_BOARD_BD);
  R(x0 + 1, y0 + 1, x1 - 1, y1 - 1, C_BOARD);
  R(x0 + 1, y0 + 1, x1 - 1, y0 + 1, C_BOARD_LT);
  R(x0 + 1, y0 + 1, x0 + 1, y1 - 1, C_BOARD_LT);
  R(x0 + 2, y0 + 4, x1 - 2, y0 + 4, C_NAIL);   // 木纹
  R(x0 + 2, y1 - 4, x1 - 2, y1 - 4, C_NAIL);
  R(x0 + 2, y0 + 2, x0 + 3, y0 + 3, C_NAIL);   // 四角钉
  R(x1 - 3, y0 + 2, x1 - 2, y0 + 3, C_NAIL);
  R(x0 + 2, y1 - 3, x0 + 3, y1 - 2, C_NAIL);
  R(x1 - 3, y1 - 3, x1 - 2, y1 - 2, C_NAIL);
}

// ---------------- 阶梯三瓣云 ----------------
static void cloud(int x0, int y0) {
  static const char *rows[6] = {
      "   ###   ",
      "  #####  ",
      " ####### ",
      "#########",
      "#########",
      " ####### "};
  for (int j = 0; j < 6; j++)
    for (int i = 0; i < 9; i++)
      if (rows[j][i] == '#') P(x0 + i, y0 + j, C_WHITE);
}

// ---------------- 草丛 ----------------
static void bush(int x, int base, int w, int h) {
  int cx = x + w / 2;
  for (int dy = 0; dy < h; dy++) {
    int y = base - dy;
    float f = 1.0f - ((float)dy / (float)h) * ((float)dy / (float)h);
    int half = (int)((w / 2.0f) * f) + 1;
    R(cx - half, y, cx + half, y, C_GREEN);
    P(cx - half - 1, y, C_GREEN_D);
    P(cx + half + 1, y, C_GREEN_D);
  }
  R(cx - 1, base - h, cx + 1, base - h, C_GREEN_D);
}

// ---------------- 砖地 ----------------
static void ground(int top) {
  R(0, top, PANEL_RES_X - 1, top, C_GROUND_L);
  R(0, top + 1, PANEL_RES_X - 1, PANEL_RES_Y - 1, C_GROUND);
  int band = 0;
  for (int y = top + 1; y < PANEL_RES_Y; y += 3, band++) {
    R(0, y, PANEL_RES_X - 1, y, C_GROUND_D);
    int off = (band % 2 == 0) ? 0 : 4;
    for (int x = off; x < PANEL_RES_X; x += 8) {
      for (int yy = y + 1; yy < y + 3 && yy < PANEL_RES_Y; yy++)
        P(x, yy, C_GROUND_D);
    }
  }
}

// ---------------- Mario (12 x 16) ----------------
static const char *MARIO[16] = {
    "....RRRRR...",
    "...RRRRRRRR.",
    "...BBBSSKS..",
    "..BSBSSSKSSS",
    "..BSBBSSSKSS",
    "..BBSSSSKKKK",
    "....SSSSSS..",
    "...BBRBBB...",
    "..BBBRBBRBBB",
    ".BBBBRRRRBBB",
    ".SSBRYBRYBSS",
    ".SSSRRRRRSSS",
    "..SSRRRRRSS.",
    "...RRR.RRR..",
    "..BBB...BBB.",
    ".BBBB...BBBB",
};

static void mario(int x0, int y0) {
  for (int j = 0; j < 16; j++) {
    for (int i = 0; i < 12; i++) {
      const uint8_t *c = nullptr;
      switch (MARIO[j][i]) {
        case 'R': c = C_RED;   break;
        case 'S': c = C_SKIN;  break;
        case 'B': c = C_BROWN; break;
        case 'K': c = C_BLACK; break;
        case 'Y': c = C_YELLOW;break;
        default:  c = nullptr; break;
      }
      if (c) P(x0 + i, y0 + j, c);
    }
  }
}

// ---------------- 整幅画面 ----------------
static void drawScene(int hh, int mm) {
  display->fillScreenRGB888(C_SKY[0], C_SKY[1], C_SKY[2]);

  // 木牌 + 分隔
  signBoard(10, 9, 53, 26);
  R(31, 10, 32, 25, C_BOARD_BD);

  // 数字
  digit(13, 13, hh / 10, C_DIGIT);
  digit(21, 13, hh % 10, C_DIGIT);
  digit(35, 13, mm / 10, C_DIGIT);
  digit(43, 13, mm % 10, C_DIGIT);

  // 云、地面、草丛、Mario
  cloud(-1, 12);
  cloud(56, 17);
  ground(56);
  bush(0, 55, 20, 10);
  bush(44, 55, 16, 6);
  mario(26, 40);
}

// ---------------- 假时间 ----------------
static const int START_H = 16;
static const int START_M = 10;
static uint32_t bootMs = 0;
static long extraMin = 0;          // 串口手动加的分钟
static int lastShown = -1;
static uint32_t lastStatusMs = 0;

static void currentTime(int &h, int &m) {
  long mins = (long)((millis() - bootMs) / 60000UL) + extraMin;
  long total = (long)START_H * 60 + START_M + mins;
  total %= 1440;
  if (total < 0) total += 1440;
  h = (int)(total / 60);
  m = (int)(total % 60);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("== Mario Clock 64x64 ==");

  HUB75_I2S_CFG::i2s_pins pins = {R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
                                  A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
                                  LAT_PIN, OE_PIN, CLK_PIN};
  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN, pins);
  mxconfig.double_buff = true;
  mxconfig.min_refresh_rate = 200;

  display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!display->begin()) {
    Serial.println("!! begin() failed");
    while (true) delay(1000);
  }
  display->setRotation(2);      // 面板倒装，整幅旋转 180°
  display->setBrightness8(128);
  display->setTextWrap(false);

  bootMs = millis();
  Serial.printf("[ok] refresh=%d Hz\n", display->calculated_refresh_rate);
  Serial.println("[cmd] 'm'+1min  'h'+1hour  'r'reset to 16:10");

  int h, m;
  currentTime(h, m);
  drawScene(h, m);
  display->flipDMABuffer();
  lastShown = h * 60 + m;
  Serial.printf("[clock] %02d:%02d\n", h, m);
}

void loop() {
  // 串口调时间（演示用）
  while (Serial.available()) {
    int ch = Serial.read();
    if (ch == 'm') { extraMin += 1; }
    else if (ch == 'h') { extraMin += 60; }
    else if (ch == 'r') { bootMs = millis(); extraMin = 0; lastShown = -1; }
  }

  int h, m;
  currentTime(h, m);
  int now = h * 60 + m;

  if (now != lastShown) {           // 分钟变了才重画
    lastShown = now;
    drawScene(h, m);
    display->flipDMABuffer();
    Serial.printf("[clock] %02d:%02d  heap=%u\n", h, m, ESP.getFreeHeap());
  }

  if (millis() - lastStatusMs > 60000UL) {   // 心跳
    lastStatusMs = millis();
    Serial.printf("[alive] %02d:%02d  heap=%u  uptime=%lus\n",
                  h, m, ESP.getFreeHeap(), (unsigned long)(millis() / 1000));
  }

  delay(50);
}


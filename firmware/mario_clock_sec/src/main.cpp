/*
 * ============================================================================
 *  马里奥时钟 v2 —— 时/分/秒三块木牌 + 蘑菇怪每秒跳起顶秒表 + 星星特效
 *  硬件：ESP32-WROOM-32E (DOIT DevKit V1) + 64x64 P3 HUB75E 面板
 *  时间：假时间，开机 18:12:04 起，每秒 +1（跳秒）
 *
 *  串口命令（115200）：'m' +1分  'h' +1时  's' +1秒  'r' 复位 18:12:04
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

// ---------------- 调色板（A 款：亮牌暗字） ----------------
static const uint8_t C_SKY[3]      = {36, 52, 168};
static const uint8_t C_BOARD_BD[3] = {104, 36, 8};
static const uint8_t C_BOARD[3]    = {238, 152, 56};
static const uint8_t C_BOARD_LT[3] = {252, 190, 96};
static const uint8_t C_NAIL[3]     = {150, 70, 16};
static const uint8_t C_DIGIT[3]    = {34, 10, 0};
static const uint8_t C_GREEN[3]    = {0, 168, 0};
static const uint8_t C_GREEN_D[3]  = {0, 96, 0};
static const uint8_t C_GROUND[3]   = {176, 76, 44};
static const uint8_t C_GROUND_D[3] = {108, 36, 18};
static const uint8_t C_GROUND_L[3] = {236, 170, 104};
static const uint8_t C_RED[3]      = {216, 40, 0};
static const uint8_t C_SKIN[3]     = {252, 188, 140};
static const uint8_t C_BROWN[3]    = {140, 60, 20};
static const uint8_t C_BLACK[3]    = {24, 12, 8};
static const uint8_t C_YELLOW[3]   = {252, 196, 40};
static const uint8_t C_WHITE[3]    = {252, 252, 252};
static const uint8_t C_GOOMBA[3]   = {150, 74, 32};
static const uint8_t C_FOOT[3]     = {92, 40, 14};

// ---------------- 绘图工具 ----------------
static inline void P(int x, int y, const uint8_t c[3]) {
  if (x >= 0 && x < PANEL_RES_X && y >= 0 && y < PANEL_RES_Y)
    display->drawPixelRGB888(x, y, c[0], c[1], c[2]);
}

static inline void R(int x0, int y0, int x1, int y1, const uint8_t c[3]) {
  if (x1 < x0 || y1 < y0) return;
  display->fillRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1, c[0], c[1], c[2]);
}

// ---------------- 3x5 数字（放大 2 倍 → 6x10） ----------------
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
  for (int j = 0; j < 5; j++)
    for (int i = 0; i < 3; i++)
      if (F35[d][j][i] == '#')
        R(x + i * 2, y + j * 2, x + i * 2 + 1, y + j * 2 + 1, col);
}

// ---------------- 木牌 ----------------
static void board(int x0, int y0, int x1, int y1) {
  R(x0, y0, x1, y1, C_BOARD_BD);
  R(x0 + 1, y0 + 1, x1 - 1, y1 - 1, C_BOARD);
  R(x0 + 1, y0 + 1, x1 - 1, y0 + 1, C_BOARD_LT);
  R(x0 + 1, y0 + 1, x0 + 1, y1 - 1, C_BOARD_LT);
  R(x0 + 2, y0 + 2, x1 - 2, y0 + 2, C_NAIL);   // 木纹（在数字上下，不穿字）
  R(x0 + 2, y1 - 2, x1 - 2, y1 - 2, C_NAIL);
  R(x0 + 2, y0 + 2, x0 + 3, y0 + 3, C_NAIL);   // 四角钉
  R(x1 - 3, y0 + 2, x1 - 2, y0 + 3, C_NAIL);
  R(x0 + 2, y1 - 3, x0 + 3, y1 - 2, C_NAIL);
  R(x1 - 3, y1 - 3, x1 - 2, y1 - 2, C_NAIL);
}

static void sign(int x0, int y0, int val, int dx, int dy) {
  board(x0 + dx, y0 + dy, x0 + dx + 17, y0 + dy + 17);
  digit(x0 + dx + 2, y0 + dy + 4, val / 10, C_DIGIT);
  digit(x0 + dx + 10, y0 + dy + 4, val % 10, C_DIGIT);
}

// ---------------- 水管 / 地面 ----------------
static void pipe(int x, int y, int h) {
  R(x, y, x + 9, y + 3, C_GREEN);
  R(x + 1, y + 4, x + 8, y + h - 1, C_GREEN);
  R(x, y, x + 9, y, C_GREEN_D);
  R(x, y, x, y + h - 1, C_GREEN_D);
  R(x + 8, y + 4, x + 8, y + h - 1, C_GREEN_D);
}

static void ground(int top) {
  R(0, top, PANEL_RES_X - 1, top, C_GROUND_L);
  R(0, top + 1, PANEL_RES_X - 1, PANEL_RES_Y - 1, C_GROUND);
  int band = 0;
  for (int y = top + 1; y < PANEL_RES_Y; y += 3, band++) {
    R(0, y, PANEL_RES_X - 1, y, C_GROUND_D);
    int off = (band % 2 == 0) ? 0 : 4;
    for (int x = off; x < PANEL_RES_X; x += 8)
      for (int yy = y + 1; yy < y + 3 && yy < PANEL_RES_Y; yy++)
        P(x, yy, C_GROUND_D);
  }
}

// ---------------- 精灵 ----------------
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

static const char *GOOMBA[12] = {
    "....GGGG....",
    "..GGGGGGGG..",
    ".GGGGGGGGGG.",
    "GGGGGGGGGGGG",
    "GGWWGGGGWWGG",
    "GGWKGGGGKWGG",
    "GGGGGGGGGGGG",
    ".GGGGGGGGGG.",
    "..GGGGGGGG..",
    "...GG..GG...",
    "..FFFF.FFFF.",
    "..FFF...FFF.",
};

static const uint8_t *pal_lookup(char ch) {
  switch (ch) {
    case 'R': return C_RED;
    case 'S': return C_SKIN;
    case 'B': return C_BROWN;
    case 'K': return C_BLACK;
    case 'Y': return C_YELLOW;
    case 'G': return C_GOOMBA;
    case 'W': return C_WHITE;
    case 'F': return C_FOOT;
    default:  return nullptr;
  }
}

template <size_t N>
static void sprite(int x0, int y0, const char *const (&sp)[N]) {
  for (size_t j = 0; j < N; j++) {
    const char *row = sp[j];
    for (int i = 0; row[i]; i++) {
      const uint8_t *c = pal_lookup(row[i]);
      if (c) P(x0 + i, y0 + (int)j, c);
    }
  }
}

// ---------------- 星星（两帧闪） ----------------
static const char *STAR_B[7] = {
    "...#...",
    "...#...",
    "..###..",
    "#######",
    "..###..",
    "...#...",
    "...#...",
};
static const char *STAR_S[5] = {
    "..#..",
    "..#..",
    "#####",
    "..#..",
    "..#..",
};

static void star(int cx, int cy, bool big) {
  if (big) {
    for (int j = 0; j < 7; j++)
      for (int i = 0; i < 7; i++)
        if (STAR_B[j][i] == '#')
          P(cx - 3 + i, cy - 3 + j, (i == 3 && j == 3) ? C_WHITE : C_YELLOW);
  } else {
    for (int j = 0; j < 5; j++)
      for (int i = 0; i < 5; i++)
        if (STAR_S[j][i] == '#')
          P(cx - 2 + i, cy - 2 + j, C_YELLOW);
  }
}

// ---------------- 整幅画面 ----------------
static void drawScene(int h, int m, int s, int gJump, int sDy, int sDx, int starF) {
  display->fillScreenRGB888(C_SKY[0], C_SKY[1], C_SKY[2]);

  sign(4, 6, h, 0, 0);                     // 时
  sign(23, 6, m, 0, 0);                    // 分
  sign(42, 6, s, sDx, -sDy);               // 秒（被顶时上移 + 抖动）

  pipe(0, 42, 14);
  ground(56);
  sprite(14, 40, MARIO);
  sprite(44, 44 - gJump, GOOMBA);

  if (starF == 1) star(50, 28, true);
  else if (starF == 2) star(50, 28, false);
}

// ---------------- 假时间 ----------------
static const int START_H = 18;
static const int START_M = 12;
static const int START_S = 4;
static uint32_t bootMs = 0;
static long extraSec = 0;
static int lastShown = -1;
static uint32_t lastStatus = 0;

static void currentTime(int &h, int &m, int &s) {
  long total = (long)START_H * 3600 + (long)START_M * 60 + START_S
               + (long)((millis() - bootMs) / 1000UL) + extraSec;
  total %= 86400;
  if (total < 0) total += 86400;
  h = (int)(total / 3600);
  m = (int)((total % 3600) / 60);
  s = (int)(total % 60);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("== Mario Clock v2 (HH:MM:SS + Goomba) ==");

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
  display->setRotation(2);
  display->setBrightness8(128);
  display->setTextWrap(false);

  bootMs = millis();
  Serial.printf("[ok] refresh=%d Hz\n", display->calculated_refresh_rate);
  Serial.println("[cmd] m=+1min h=+1hour s=+1sec r=reset");

  int h, m, s;
  currentTime(h, m, s);
  drawScene(h, m, s, 0, 0, 0, 0);
  display->flipDMABuffer();
  lastShown = h * 3600 + m * 60 + s;
  Serial.printf("[clock] %02d:%02d:%02d\n", h, m, s);
}

void loop() {
  while (Serial.available()) {
    int ch = Serial.read();
    if (ch == 'm') extraSec += 60;
    else if (ch == 'h') extraSec += 3600;
    else if (ch == 's') extraSec += 1;
    else if (ch == 'r') { bootMs = millis(); extraSec = 0; lastShown = -1; }
  }

  int h, m, s;
  currentTime(h, m, s);

  uint32_t ms = millis() % 1000;          // 本秒内的进度
  int gJump, sDy, sDx, starF;

  if (ms < 70) {
    gJump = (int)(12L * ms / 70);
    sDy = 0; sDx = 0; starF = 0;
  } else if (ms < 140) {
    gJump = 12; sDy = 2; sDx = -1; starF = 1;
  } else if (ms < 210) {
    gJump = 12; sDy = 2; sDx = 1; starF = 2;
  } else if (ms < 320) {
    gJump = (int)(12L * (320 - ms) / 110);
    sDy = 0; sDx = 0; starF = 2;
  } else {
    gJump = 0; sDy = 0; sDx = 0; starF = 0;
  }

  int nowKey = h * 3600 + m * 60 + s;
  bool animating = (ms < 320);

  if (nowKey != lastShown || animating) {
    if (nowKey != lastShown) {
      Serial.printf("[clock] %02d:%02d:%02d\n", h, m, s);
      lastShown = nowKey;
    }
    drawScene(h, m, s, gJump, sDy, sDx, starF);
    display->flipDMABuffer();
  }

  if (millis() - lastStatus > 60000UL) {
    lastStatus = millis();
    Serial.printf("[alive] heap=%u uptime=%lus\n", ESP.getFreeHeap(), millis() / 1000);
  }

  delay(12);
}

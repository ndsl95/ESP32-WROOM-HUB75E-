# P3 192×192mm 点阵屏点亮指南（ESP32-WROOM-32E / DevKit V1 + 可调 5V 电源）

> 三句话：屏是 **64×64 像素 / 1/32 扫描 / HUB75E 16 针**；你手上这块是 **ESP32-WROOM-32E（DOIT DevKit V1，30 针）**，
> 板上丝印的 `Dxx` 就是 `GPIOxx`（D25 = GPIO25）；把 14 根信号线按表接上、电源给 5.0V / 峰值 4–6A 就能点亮。

> ⚠️ **先纠正一件事**：你最早说是 ESP32-S3-WROOM，但照片里模组丝印是 **ESP32-WROOM-32E**，这是经典 ESP32（双核 240MHz，没有原生 USB）。
> 好消息是同一个库照样支持它，用法完全一样，只是**引脚号**和**编译时选的板子**要换成下面这套。本指南已按 32E 重写。

---

## 0. 本目录里的东西

| 文件 | 说明 |
| --- | --- |
| `esp32-devkit-v1-board.jpg` | 你拍的板子：ESP32-WROOM-32E，30 针 DevKit V1 |
| `hub75-out-connector.jpg` | 你拍的面板背面 HUB75 口（16P，丝印 R1…OE） |
| `p3-module-back-power.jpg` | 你拍的模组背面：4P 电源口（VCC / GND）+ HUB75 OUT |
| `hub75-pin-map.png` | **接线速查图**：16 个脚位 ↔ D 号 / GPIO，打印出来照着接 |
| `wiring-diagram.png` | 接线总图：电源、ESP32、电平转换、面板之间的关系 |
| `firmware/p3_64x64_test/` | 可直接编译上机的 PlatformIO 自检工程（已按 ESP32 编译通过） |
| `firmware/gpio_scan/` | GPIO 扫描器（以后换板子、分不清 D 号时用得上） |

---

## 1. 先认清这块屏

### 1.1 它是 64×64

192 mm ÷ 3 mm（P3 点间距）= **64 像素**，64×64 = 4096 颗 RGB 灯珠。

### 1.2 它是 1/32 扫描（最关键的一点）

你第一张照片的丝印：左列 `R1 B1 R2 B2 LA LC CLK OE`，右列 `G1 GND G2 LE LB LD LAT GND`。
按标准 HUB75 的 2×8 编号排开就是：

| 脚 | 信号 | 含义 | 脚 | 信号 | 含义 |
| --- | --- | --- | --- | --- | --- |
| 1 | R1 | 上半屏红 | 2 | G1 | 上半屏绿 |
| 3 | B1 | 上半屏蓝 | 4 | GND | 地 |
| 5 | R2 | 下半屏红 | 6 | G2 | 下半屏绿 |
| 7 | B2 | 下半屏蓝 | 8 | **LE** | **第 5 根地址线（E）** |
| 9 | LA | 地址 A | 10 | LB | 地址 B |
| 11 | LC | 地址 C | 12 | LD | 地址 D |
| 13 | CLK | 时钟 | 14 | LAT | 锁存 |
| 15 | OE | 输出使能（低有效） | 16 | GND | 地 |

有 **LA~LE 五根地址线** → 2⁵ = 32 次扫描 → **1/32 扫描**，每次同时点亮上下各一行。
漏接第 8 脚（LE）的典型现象：**上半屏正常、下半屏重复上半屏**，或者整屏错行。这是 64×64 屏最常见的坑。

![HUB75E 引脚与 GPIO 对照](hub75-pin-map.png)

### 1.3 接口是 HUB75E，16P，2.54mm 间距

带防呆缺口的 2×8 排针座，配 **16P IDC 排线**（红边 = 1 脚）或 HUB75 转接板。
单块模组通常只有这一个口，标 `OUT` 是「给下一块级联用」的意思，单块使用时它就是信号入口。
**板上若另有 `IN` 口，优先接 IN；接 OUT 全黑时先怀疑这里。**

### 1.4 电源口是 4P（VCC / GND）

第二张照片里那个金色 4P 座，丝印 `VCC` … `GND`，4 个针一般 **两两并联**（2×VCC + 2×GND）增加载流。
**上电前务必用万用表确认**：

- 蜂鸣档：标 VCC 的针 ↔ 板上大电解电容**正极**（或保险丝输入端）应导通；
- 标 GND 的针 ↔ 金属外壳 / HUB75 的 4、16 脚应导通；
- VCC 与 GND 之间**不能**短路（电容充电瞬间表笔摆一下属正常）。

针距常见 2.0 / 2.5 / 2.54 mm，量一下再买端子线；临时测试可直接焊两根线，焊完热熔胶固定。

---

## 2. 供电（90% 的翻车都在这里）

### 2.1 电流要多少

| 项目 | 数值 |
| --- | --- |
| 模组面积 | 0.192 × 0.192 = **0.0369 m²** |
| **实测满白（亮度 255，4.9V）** | **1.70 A / 8.3 W** ← 这块屏的真实值 |
| 折算功耗密度 | 约 **225 W/m²**（低功耗版本，比常见 P3 的 500–800 W/m² 省很多） |
| 亮度 200 / 150 / 100 / 60 | 约 1.33 / 1.00 / 0.67 / 0.40 A（电流基本随亮度线性） |
| 日常画面（黑底仪表） | 约 **0.3–0.8 A** |

**结论：5V/2A 的适配器就能带这块屏**（满亮是 85% 负载，偏满；亮度压到 200 以下就只占 65%）。
想要余量或以后加第二块，选 5V/3A~5A 即可，不需要 10A。

> 注：不同批次/不同驱动 IC 恒流值的 P3 屏差别很大，通用规格表写 500–800 W/m²。
> 换屏或加屏时，用 `firmware/full_white_test` 重新量一次再选电源。

### 2.2 电源怎么设

1. **空载**把输出调到 **5.00 V**（4.9–5.1 都行，**不要超过 5.2 V**，灯驱 IC 耐压一般 5.5V）。
2. **限流先设 2 A**，第一次上电看有没有异常；正常后再放到 8 A。
3. 用**万用表在面板端**再量一次——线细线长会掉 0.2–0.3V，以面板端为准。
4. 面板 VCC–GND 之间并一颗 **1000 µF / 16V 电解电容**，越靠近面板越好。
5. 线材：**20 AWG 以上**，红黑各一根，长度 < 30 cm。

### 2.3 上电顺序（重要）

```
接好 GND（电源负极、ESP32 GND、面板 GND 三者连通）
        ↓
给面板 5V
        ↓
最后插 HUB75 信号排线
```

**断电反序。** 带电插拔排线，地线先断的瞬间信号会倒灌进面板第一级 74HC245，很容易打坏。

### 2.4 必须共地

ESP32 的 GND 和面板电源的 GND 一定要连（一根 20AWG 线）。不共地会出现画面抖动、随机亮线、颜色发虚，甚至 ESP32 复位。

### 2.5 顺便给 ESP32 供电

这块板有 **VIN** 脚（顶在 AMS1117 前面，可吃 5V），直接把电源的 +5V 接到 VIN、GND 接到 GND 就行，
不用再插一根 USB 线（USB 只用来烧程序）。**注意：VIN 和 USB 同时插着一般也没事，但养成只用一个电源的习惯更安全。**

---

## 3. 接线

![接线总图](wiring-diagram.png)

### 3.0 这块板怎么认脚

照片上两块丝印，按 USB 口朝下的方向看：

| 左排（从 USB 端起） | 右排（从 USB 端起） |
| --- | --- |
| VIN, GND, D13, D12, D14, D27, D26, D25, D33, D32, D35, D34, VN, VP, EN | 3V3, GND, D15, D2, D4, D16, D17, D5, D18, D19, D21, RX0, TX0, D22, D23 |

**关键：`Dxx` 就是 `GPIOxx`**（这套命名沿用 DOIT DevKit V1，不是顺序编号）。
所以 `D25` = GPIO25、`D22` = GPIO22，直接用下面的表接线，不用换算。

> 只有 D2 特殊：它接了板载蓝色 LED（丝印 `D2` 旁边那颗），本方案没用它。

### 3.1 完整对照表（16 针 → 板上丝印）

| 面板脚 | 信号 | 板上丝印 | GPIO | 说明 |
| --- | --- | --- | --- | --- |
| 1 | R1 | **D25** | 25 | 左排 |
| 2 | G1 | **D26** | 26 | 左排 |
| 3 | B1 | **D27** | 27 | 左排 |
| 4 | GND | **GND** | — | 左排第 2 个 |
| 5 | R2 | **D14** | 14 | 左排 |
| 6 | G2 | **D12** | 12 | 左排（注意见 3.2 第 3 条） |
| 7 | B2 | **D13** | 13 | 左排 |
| 8 | **LE (E)** | **D22** | 22 | 右排倒数第 2 个，**别漏** |
| 9 | LA (A) | **D23** | 23 | 右排最后一个 |
| 10 | LB (B) | **D19** | 19 | 右排 |
| 11 | LC (C) | **D5** | 5 | 右排 |
| 12 | LD (D) | **D17** | 17 | 右排 |
| 13 | CLK | **D16** | 16 | 右排 |
| 14 | LAT | **D4** | 4 | 右排 |
| 15 | OE | **D15** | 15 | 右排 |
| 16 | GND | **GND** | — | 右排第 2 个 |

这套就是**库对 ESP32 的默认引脚**，只有 LE 是我替你选的 D22（库里默认是 -1，必须自己指定）。
用默认值的好处：以后看别人的例程、换库版本，引脚都不用改。

### 3.2 这块板选脚要避开的坑

- **D34 / D35 / VN / VP 只能输入**，做不了输出，别拿来当信号线（本表没用）。
- **D6–D11 接在 Flash 上**，本板也没引出，永远别用。
- **D12 是 strapping 脚**（上电时决定 Flash 电压）：如果插着屏上电出现「反复重启 / 进不了下载模式」，
  把 G2 从 **D12 挪到 D18**，代码里 `#define G2_PIN 18`。正常情况不用改。
- **D12/D13/D14/D15 同时是 JTAG 脚**，当普通 GPIO 用没问题，只是以后用 JTAG 调试会冲突。
- **D2 / D5 / D15 也是 strapping 脚**，但都有内部上拉/下拉，本方案实测无影响。
- 想换 LE 的脚：**D2 / D18 / D21 / D32 / D33** 都空着，改 `E_PIN` 即可。

### 3.3 关于 3.3V 和 5V 电平

ESP32 输出 3.3V，HUB75 面板逻辑是 5V。**排线 ≤ 20 cm 时绝大多数屏能直接认 3.3V**，先直连试。

若出现雪花、随机亮点、整体偏色、跑一会儿就乱 → 加电平转换：

- **74AHCT245 × 2**（14 路）：VCC 接 5V，A 侧接 ESP32（3.3V），B 侧接面板，`DIR` 接高（A→B），`/OE` 接 GND，每片 VCC-GND 并 100nF。
- 或成品 **HUB75 电平转换/驱动板**（树莓派生态很多），接插更省事。
- 别用 74HC245（CMOS），要 **AHCT / HCT** 才吃 3.3V 输入。

### 3.4 线材怎么弄最省事

| 方案 | 做法 | 评价 |
| --- | --- | --- |
| A（推荐） | 16P IDC 排线（2.54mm，2×8）+ IDC 转接板 → 杜邦线到 ESP32 | 最稳，1 脚有红边 |
| B | 杜邦母头直接插 2×8 排针 | 能用，容易插错、接触不良 |
| C | 洞洞板焊 16P 座 + 排针 | 最稳，适合最终成品 |

> 1 脚怎么找：排线红边那根是 1 脚；面板座上 1 脚常有三角/方形焊盘标记，对应丝印 `R1`。

---

## 4. 软件

### 4.1 方案 A：PlatformIO（推荐，本仓库已配好并编译通过）

```
firmware/p3_64x64_test/
├── platformio.ini      ; board = esp32doit-devkit-v1
└── src/main.cpp
```

```bash
cd firmware/p3_64x64_test
pio run -t upload          # 编译 + 烧录
pio device monitor         # 串口 115200
```

依赖已在 `platformio.ini` 里声明，首次运行自动下载：

- `mrfaptastic/ESP32 HUB75 LED MATRIX PANEL DMA Display@^3.1.3`
- `adafruit/Adafruit GFX Library@^1.11.11`

> 本机实测：**Arduino-ESP32 核心 3.3.12** 下编译链接通过，RAM 7.2%、Flash 24.9%（固件约 320 KB）。

### 4.2 方案 B：Arduino IDE

1. 开发板管理器装 **esp32 by Espressif Systems**（2.x / 3.x 都行；已实测 3.3.12）。
2. 库管理器装 **ESP32 HUB75 LED MATRIX PANEL DMA Display**（MrCodetastic）+ **Adafruit GFX Library**。
3. **开发板选 `DOIT ESP32 DEVKIT V1`**（没有就选 `ESP32 Dev Module`）。
   其它设置保持默认：Flash 4MB、Upload 921600、PSRAM 不用管（这块板本来没有）。
4. 把 `firmware/p3_64x64_test/src/main.cpp` 整个粘进新建的 `.ino` 里，编译上传。

> 上传失败就按住 `BOOT` 键点上传、出现 `Connecting...` 再松手；或把 Upload Speed 降到 115200。

### 4.3 最小可运行代码（核心 30 行）

```cpp
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

#define PANEL_RES_X 64
#define PANEL_RES_Y 64
#define PANEL_CHAIN 1

#define R1_PIN  25   // D25
#define G1_PIN  26   // D26
#define B1_PIN  27   // D27
#define R2_PIN  14   // D14
#define G2_PIN  12   // D12
#define B2_PIN  13   // D13
#define A_PIN   23   // D23
#define B_PIN   19   // D19
#define C_PIN   5    // D5
#define D_PIN   17   // D17
#define E_PIN   22   // D22  ★ 1/32 扫描必须有，漏了只亮一半
#define LAT_PIN 4    // D4
#define OE_PIN  15   // D15
#define CLK_PIN 16   // D16

MatrixPanel_I2S_DMA *display = nullptr;

void setup() {
  Serial.begin(115200);

  HUB75_I2S_CFG::i2s_pins pins = {R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
                                  A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
                                  LAT_PIN, OE_PIN, CLK_PIN};
  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN, pins);
  mxconfig.min_refresh_rate = 120;

  display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!display->begin()) { Serial.println("begin() failed"); while (1) delay(1000); }

  display->setBrightness8(96);            // 先 40% 亮度
  display->fillScreenRGB888(255, 0, 0);   // 满屏红
  delay(600);
  display->fillScreenRGB888(0, 255, 0);   // 满屏绿
  delay(600);
  display->fillScreenRGB888(0, 0, 255);   // 满屏蓝
  delay(600);
  display->clearScreen();

  display->setTextColor(display->color565(255, 255, 255));
  display->setCursor(2, 4);
  display->print("P3 64x64");
  display->setCursor(2, 24);
  display->print("ESP32 32E");
}

void loop() {}
```

`main.cpp` 里是完整版：五色自检 + 四角定位块 + 沿边框跑动光点（查错行/撕裂）+ 实时 FPS。

### 4.4 几个可能用得上的参数

| 参数 | 什么时候改 |
| --- | --- |
| `mxconfig.gpio.e = 22` | 换 LE 引脚时 |
| `mxconfig.driver = HUB75_I2S_CFG::FM6126A` | 画面像「没初始化」——暗、偏色、只有暗纹。可依次试 `FM6126A` / `ICN2038S` / `FM6124` / `MBI5124` |
| `mxconfig.clkphase = false` | 花屏、竖条纹、随机亮点，且已排除电平和排线问题 |
| `mxconfig.i2sspeed = HZ_8M` | 排线较长时降频换稳定（默认 10MHz） |
| `display->setBrightness8(x)` | 0–255；室内 60–120 足够，也是限流的软手段 |
| `display->setRotation(2)` | 屏装反了（180°）：整屏连文字、坐标一起转，改一行即可 |
| `mxconfig.double_buff = true` + `display->flipDMABuffer()` | **画面撕裂、整屏闪白必开**；画在后台缓冲，画完再推屏 |
| `mxconfig.i2sspeed = HZ_20M` | 想把刷新率再翻一倍（排线要短，可能需要试） |

---

## 5. 第一次点亮：照着做

1. **空载测电源**：调到 5.00 V，限流 2 A，关输出。
2. **只接电源**（不接 ESP32、不插排线）：面板应全黑、电流 < 0.3 A；顶到限流立刻断电查极性。
3. **接共地**：电源负极 ↔ 面板 GND ↔ ESP32 GND（顺便把 +5V 接到 VIN 也可以）。
4. **接 14 根信号线**，对照 `hub75-pin-map.png` 逐根确认，**特别是第 8 脚 → D22**。
5. **烧录** `p3_64x64_test`，串口 115200 应打印 `display->begin() OK`。
6. 看到 红→绿→蓝→白→黑 依次全屏闪过 → **成功**。
7. 看到四角定位块和跑动光点 → 扫描映射正确（左上角应是红色块，(0,0) 在左上）。
8. 稳定后限流放到 8 A、亮度调到 128 以上，全白跑 2 分钟，摸摸电源线和面板背面（温热正常，烫手就是线细或电源虚标）。

---

## 6. 故障排查

| 现象 | 最可能的原因 | 处理 |
| --- | --- | --- |
| 全黑，串口 `begin() OK` | LE 没接 / `E_PIN` 没设 | 接第 8 脚 → D22 |
| **上半屏正常、下半屏重复** | 1/32 扫描缺 E | 同上，最常见 |
| 全黑，`begin()` 就失败 | 引脚冲突 / 用到了 34–39 | 换脚；34–39 只能输入 |
| 全黑，一点反应没有 | 接在 `OUT`（缓冲输出）上；OE 没接 | 找 `IN` 口；量 D15 是否为低 |
| 插上屏后板子反复重启 | G2 挂在 D12（strapping） | 拔掉 D12 试；改用 D18（`G2_PIN 18`） |
| 整屏雪花、随机亮点 | 3.3V 电平不够 / 排线太长 / 没共地 | 加 74AHCT245；排线 ≤20cm；补地线 |
| 画面上下错位、斜纹 | 地址线 LA–LD 顺序错 | 按表重接 D23/D19/D5/D17 |
| 颜色错乱（红蓝互换） | R/B 接反；或驱动芯片要初始化 | 换 D25↔D27、D14↔D13；试 `mxconfig.driver` |
| 整体很暗、只有暗纹 | FM6126A / ICN2038S 未初始化 | `mxconfig.driver = ...FM6126A` |
| 跑一会儿闪、ESP32 复位 | 供电不足 / 线太细 / 无电容 | 加大电源、加 1000µF、缩短电源线 |
| 上传失败 | 进不了下载模式 | 按住 BOOT 点上传；降速到 115200 |
| 图像镜像/上下颠倒 | 面板安装方向 | `display->setRotation(2);` 一行搞定，不用改接线 |
| **整屏一下一下闪白 / 撕裂** | 单缓冲时"边扫边画" | `mxconfig.double_buff = true` + 每帧 `flipDMABuffer()` |
| 频闪明显（整体） | 刷新率低 / 电源纹波 | `min_refresh_rate` 提到 200 以上；加 1000µF；加粗电源线 |

---

## 7. 点亮之后能做什么

- **提高刷新率**：`min_refresh_rate = 120`，手机拍照不闪；经典 ESP32 的 I2S DMA 跑 64×64 单屏很轻松。
- **双缓冲**：`mxconfig.double_buff = true;` 配合 `flipDMABuffer()`，切换画面不撕裂（多占 8KB RAM）。
- **级联**：多块屏 `PANEL_CHAIN = n`，前一块 OUT 接后一块 IN，总宽 = 64×n；坐标映射用 `VirtualMatrixPanel`。
- **做仪表**（看你的目录名）：64×64 画圆弧刻度 + 指针 + 大号数字完全够用；配 WiFi 拉 MQTT/HTTP 数据，或加 I2S 麦克风做频谱。
- **动画/GIF**：`AnimatedGIFPanel_LittleFS` 示例，GIF 放 LittleFS 循环播。

---

## 8. 参考

- 库与文档：<https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA>
- ESP32 DevKit V1 引脚图（30 针）：<https://www.doit.am/>
- HUB75 引脚定义与扫描类型：<https://www.waveshare.com/wiki/RGB-Matrix-P3-64x64-F>
- 电源与地线最佳实践：<https://github.com/hzeller/rpi-rgb-led-matrix/blob/master/wiring.md#a-word-about-power>




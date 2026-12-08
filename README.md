# P3 64×64 LED 点阵屏 × ESP32-WROOM-32E

用一块 **ESP32 DevKit V1（ESP32-WROOM-32E，30 针）** 驱动 **192×192mm / P3 / 64×64** 的 HUB75E 全彩点阵屏。
仓库里是这一路踩坑踩出来的固件、接线图和排障笔记，目标场景是**电动车维修店的滚动广告牌**（先做单屏，后面级联 4 块）。

![马里奥时钟](docs/preview/mario-clock-digital-x10.png)

---

## 硬件清单

| 部件 | 规格 | 备注 |
| --- | --- | --- |
| 点阵屏 | P3 / 192×192mm / 64×64 / 1/32 扫描 / HUB75E 16P | 5V 供电，满白实测 **1.7 A** |
| 主控 | ESP32 DevKit V1（ESP32-WROOM-32E，30 针，CH340） | 板载丝印 `Dxx` 就是 `GPIOxx` |
| 电源 | 5V / 2A 起步（推荐 3A~5A） | 级联 4 块建议 5V/10A 以上 |
| 电平转换（可选） | 74AHCT245 × 2 | 3.3V → 5V，排线长或花屏时加 |
| 电容 | 1000 µF / 16V | **并在线 VCC-GND，必装** |
| 排线 | 16P IDC（2.54mm，2×8） | 红边 = 1 脚 |

## 快速开始

```bash
# 1) 装 PlatformIO（VS Code 扩展或 CLI 都行）
# 2) 克隆到【纯英文路径】（中文路径会导致链接失败，见 docs/build.md）
git clone <你的仓库地址>

# 3) 接线（16P 排线，红边对 R1 / 1 脚）
#    docs/hub75-pin-map.png 打印出来照着接

# 4) 编译烧录
cd firmware/mario_clock
pio run -t upload
pio device monitor          # 115200
```

屏幕依次闪过 五色 → 进入马里奥时钟。串口发 `m` 时间 +1 分钟，`h` +1 小时，`r` 复位到 16:10。

## 接线速查

![HUB75E 引脚](docs/hub75-pin-map.png)

完整说明见 [docs/guide.md](docs/guide.md)。

## 目录结构

```
.
├── README.md
├── LICENSE
├── docs/
│   ├── guide.md                   ← 完整指南：屏识别 / 供电 / 接线 / 编译 / 排障
│   ├── build.md                   ← 换台电脑从零编译
│   ├── clock.md                   ← 马里奥时钟的实现说明
│   ├── cascade.md                 ← 4 块级联：接线、电源分配、验收顺序
│   ├── cascade-4panel.png         ← 4 块级联接线图
│   ├── hub75-pin-map.png          ← 16P ↔ GPIO 速查图
│   ├── wiring-diagram.png         ← 接线总图
│   ├── hub75-out-connector.jpg    ← 实物：面板 HUB75 口
│   ├── p3-module-back-power.jpg   ← 实物：面板 4P 电源口
│   ├── esp32-devkit-v1-board.jpg  ← 实物：ESP32 板
│   └── preview/                   ← 画面设计稿（64×64 原始像素 + 10 倍放大）
└── firmware/
    ├── mario_clock/               ← 马里奥时钟：时/分 两牌版
    ├── mario_clock_sec/           ← 马里奥时钟 v2：时/分/秒 + 蘑菇怪顶秒表 + 星星
    ├── p3_64x64_test/             ← 点亮自检：五色 + 四角 + 跑圈 + FPS
    ├── full_white_test/           ← 全白满亮，测电流
    ├── brightness_sweep/          ← 亮度分档循环，测「亮度 ↔ 电流」曲线
    └── gpio_scan/                 ← GPIO 扫描器，确认 D 号对应哪个 GPIO
```

## 固件一览

| 目录 | 用途 | 串口命令 |
| --- | --- | --- |
| `mario_clock` | 马里奥时钟：时/分 两牌版（假时间） | `m` / `h` / `r` |
| `mario_clock_sec` | 马里奥时钟 v2：加秒、每秒蘑菇怪顶牌 + 星星 | `s` / `m` / `h` / `r` |
| `p3_64x64_test` | 点亮自检：五色、四角定位块、沿边框跑动光点、FPS | — |
| `full_white_test` | 全白 + 满亮度，配合电流表测功耗 | — |
| `brightness_sweep` | 全白，每 6 秒换一档亮度（255→60），测电流曲线 | — |
| `gpio_scan` | 逐个 GPIO 拉高拉低，用万用表反查丝印 D 号 | — |

全部工程共用同一套引脚定义和硬件配置，改 `PANEL_CHAIN` 即可级联。

## 实测数据

| 项目 | 数值 |
| --- | --- |
| 满白满亮（4.9V） | **1.70 A / 8.3 W**（约 225 W/m²，属于低功耗屏） |
| 面板扫描刷新率（单块） | **256 Hz**（`min_refresh_rate = 200`，双缓冲） |
| 主循环帧率 | 52~56 fps（全屏重绘） |
| 内存占用 | 双缓冲 + 时钟画面：空闲堆 ≈ 247 KB |
| 编译结果 | Arduino-ESP32 核心 3.3.12，Flash 约 25% |

## 级联能力（单块 ESP32）

刷新率随宽度线性下降（10MHz 像素时钟，实测 1 块 = 256Hz）：

| 级联 | 分辨率 | 屏体 | 刷新率 | 建议 |
| --- | --- | --- | --- | --- |
| 1 | 64×64 | 192×192mm | 256 Hz | 轻松 |
| 2 | 128×64 | 384×192mm | ~128 Hz | 轻松 |
| **4** | **256×64** | **768×192mm** | **~64 Hz** | **推荐** |
| 6 | 384×64 | 1152×192mm | ~43 Hz | 需 20MHz 时钟 |
| 8+ | — | — | <32 Hz | 建议改用成品 LED 控制卡 |

内存不是瓶颈（每块约 18–20 KB，双缓冲），**刷新率才是**。

4 块的具体接线、电源分配和到货验收顺序：见 [docs/cascade.md](docs/cascade.md)。

> ⚠️ `20MHz` 指的是 **HUB75 并行像素时钟（CLK 线）**，不是 QSPI 那种串行时钟，不能拿 80MHz QSPI 的经验类比。
> 库的 `clk_speed` 枚举上限就是 `HZ_20M`，再高要改库；而且面板入口的 74HC245 和 2.54 排线在 20MHz 以上容易出错。

## 已知的坑（都踩过了）

1. **第 8 脚 LE（第 5 根地址线）必须接** —— 不接就只亮一半 / 下半屏重复上半屏。这是 64×64 最常见的坑。
2. **必须接 `IN`，不是 `OUT`** —— `OUT` 是级联给下一块的缓冲输出，驱动它基本全黑。
3. **单缓冲 + 每帧 `clearScreen()` = 严重频闪** —— 开 `double_buff` + `flipDMABuffer()` 后 256Hz，肉眼看不到闪。
4. **`D12` 是 strapping 脚**（Flash 电压）—— 插着屏上电若反复重启，把 G2 从 D12 挪到 D18。
5. **中文路径编译会失败** —— 链接器打不开 `firmware.map`。工程必须放在纯英文路径下。
6. **D34/D35/VN/VP 只能输入**，不能做输出；D6–D11 接在 Flash 上，别碰。
7. 带电插拔 HUB75 排线容易打坏面板第一级 74HC245，**先断电再插**。

更详细的排障表见 [docs/guide.md](docs/guide.md)。

## 许可

MIT，见 [LICENSE](LICENSE)。用到的第三方库：

- [ESP32-HUB75-MatrixPanel-DMA](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA)（MIT）
- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)（BSD）


# 在另一台电脑上从零编译

本文假设你换了一台干净的电脑（Windows / macOS / Linux 都适用），要把仓库里的固件编译并烧到板子上。

---

## 0. 最重要的一条：路径不能带中文

PlatformIO 的链接器（`ld.exe`）不认非 ASCII 路径，会报：

```
cannot open map file Q:/led<乱码>/firmware/.../firmware.map: No such file or directory
collect2.exe: error: ld returned 1 exit status
```

所以仓库**必须放在纯英文路径**下，例如：

- ✅ `D:\work\p3-clock`
- ✅ `C:\Users\me\Documents\led-matrix`
- ❌ `D:\我的项目\LED仪表`
- ❌ `Q:\led仪表`

（代码本身没问题，纯路径问题。实在要放中文目录，就只能先复制到临时英文目录编译，再手动烧。）

---

## 1. 装 PlatformIO

**方式 A：VS Code（推荐）**

1. 装 [VS Code](https://code.visualstudio.com/)
2. 扩展市场搜 **PlatformIO IDE**，安装
3. 重启 VS Code，左侧出现蚂蚁图标即成功

**方式 B：命令行（更轻）**

```bash
pip install platformio
pio --version
```

首次编译会自动下载工具链（约 1 GB），需要联网，等几分钟。

---

## 2. 克隆仓库

```bash
git clone <你的仓库地址> D:\work\p3-clock
cd D:\work\p3-clock
```

或者直接下载 ZIP 解压到英文路径。

---

## 3. 编译 + 烧录

每个固件是**独立的 PlatformIO 工程**，进对应目录操作：

```bash
cd firmware/mario_clock

pio run                    # 只编译
pio run -t upload          # 编译 + 烧录
pio device monitor         # 串口监视（115200，Ctrl+C 退出）
```

VS Code 里则是：`File → Open Folder → firmware/mario_clock`，然后点左下角 **✓** 编译、**→** 烧录、**插头**图标开串口。

**端口自动识别失败时**，手动指定：

```bash
pio run -t upload --upload-port COM5      # Windows
pio run -t upload --upload-port /dev/ttyUSB0   # Linux/macOS
```

查端口：

```bash
pio device list
```

---

## 4. 版本对照（本机已验证）

| 组件 | 版本 |
| --- | --- |
| PlatformIO Core | 6.x |
| 平台 `espressif32` | **55.3.312**（pioarduino 分支） |
| Arduino-ESP32 核心 | **3.3.12** |
| ESP32 HUB75 库 | 3.1.3 |
| Adafruit GFX | 1.13.0 |
| 开发板 | `esp32doit-devkit-v1`（DOIT ESP32 DEVKIT V1） |

查看自己机器上的实际版本：

```bash
pio pkg list
```

> 如果你新装的 PlatformIO 拉到的是**官方** `espressif32 6.x`（Arduino core 2.0.x），代码一般也能编；
> 若报 API 不存在的错误，装回上表的 pioarduino 平台即可（`pio pkg install --platform https://github.com/pioarduino/platform-espressif32/releases/...`）。
> 库本身要求 Arduino-ESP32 ≥ 2.0。

---

## 5. 常见错误

| 现象 | 原因 | 解决 |
| --- | --- | --- |
| `cannot open map file ...` | 路径含中文/空格 | 换纯英文路径 |
| `Failed to connect to ESP32: Timed out` | 没进下载模式 | 按住板子 `BOOT` → 点上传 → 出现 `Connecting...` 再松开 |
| `Could not open port 'COMx'` | 端口被占用 | 关掉其他串口工具（Arduino IDE 监视器、Putty） |
| 设备管理器看不到串口 | CH340 驱动没装 | 装 [CH340 驱动](https://www.wch.cn/downloads/CH341SER_EXE.html) |
| 编译报 `ESP32-HUB75...h: No such file` | 依赖没下载 | 删掉 `.pio` 目录重来；或 `pio pkg install` |
| 上传成功但没反应 | 复位/供电 | 按一下 `EN` 键；确认面板 5V 和共地 |
| 串口全是乱码 | 波特率不对 | 115200（ESP32 的 ROM 日志也是 115200） |

---

## 6. 用 Arduino IDE 也行

不想装 PlatformIO 的话：

1. 开发板管理器装 **esp32 by Espressif Systems**
2. 库管理器装 **ESP32 HUB75 LED MATRIX PANEL DMA Display** + **Adafruit GFX Library**
3. 开发板选 **DOIT ESP32 DEVKIT V1**（或 `ESP32 Dev Module`），PSRAM 选 Disabled
4. 把 `firmware/<工程>/src/main.cpp` 的内容整个粘进新建的 `.ino`

注意：Arduino IDE 里 `main.cpp` 也能直接当 `.ino` 用（`#include <Arduino.h>` 不会有问题）。

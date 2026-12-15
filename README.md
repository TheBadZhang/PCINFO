# PC Info

基于 [CUI 1.5.0](https://github.com/yappologistic/CUI)（即时模式原生 UI 库）与
[hwinfo 2025.05.09](https://github.com/lfreist/hwinfo)（跨平台硬件信息库）构建的
Windows 硬件信息查看器。Dense 技术风界面，支持浅色 / 深色 / 跟随系统主题与中英文切换。

![浅色 · 中文](shot-light-zh.png)

![深色 · 中文](shot-dark-zh.png)

---

## 功能

- **硬件概览表**：操作系统、主板、CPU、内存条（逐条）、显卡、磁盘、网卡（逐块）九个区块，
  用彩色徽标表达关键规格（DDR4、NVMe、SSD、iGPU、Ethernet、缓存、频率、链路速率、IP）。
- **KPI 概览卡**：CPU 占用率、内存用量、系统盘容量、开机时长。
- **实时状态卡**：CPU / 内存 / 系统盘占用率的 48 点历史曲线（每 0.5 秒采样一次，窗口约 24 秒；启动时先快速采样几帧填满曲线）。
- **刷新**：右上角「刷新」按钮或 `R` 手动重新采集全部硬件信息；「自动刷新」开关控制实时指标轮询（默认开启，0.5 秒一次）。
  事件驱动的循环在没有鼠标/键盘输入时也会按 0.5 秒定时唤醒刷新；拖动和缩放窗口期间内容同样持续刷新
  （Windows 的模态拖拽循环里由 `WM_ENTERSIZEMOVE` 定时器驱动 CUI 的 live frame）。
- **主题**：浅色 / 深色 / 跟随系统三段分段控件（与语言选择同一种组件），或 `T` 循环切换。
- **语言**：EN / 中文分段控件或 `L` 切换；英文界面下系统名称也显示为英文（注册表 `ProductName` + 构建号推导）。
- **截图**：底部栏截图按钮或关于对话框里的「保存截图」，输出 `pc-info-YYYYMMDD-HHMMSS.png`。
- **关于对话框**：`F1`；展示 CUI / hwinfo 版本、构建日期、渲染后端与快捷键。
- **响应式**：窗口变窄时隐藏次要徽标、收紧内边距；最小窗口 900 × 560，内容区自动滚动。
- **中文字体**：启动时从 `C:\Windows\Fonts` 加载 `msyh.ttc`（微软雅黑）作为 CUI 内置字体的兜底，
  缺字时按 `msyh.ttf → simsun.ttc → simhei.ttf → Deng.ttf → msjh.ttc` 顺序回退。

## 构建

依赖：Windows 10/11 x64、[xmake](https://xmake.io)（已装 MSVC：Visual Studio 2022/2026）。

```powershell
xmake f -m release
xmake build pcinfo
xmake run pcinfo
```

首次构建会由 xmake 自动下载并编译 CUI 与 hwinfo 包；产物在
`build\windows\x64\release\pcinfo.exe`。

## 运行参数

```text
pcinfo.exe [--lang en|zh] [--theme light|dark|system]
           [--width N] [--height N] [--soft]
           [--about] [--shot out.png] [--frames N]
```

| 参数 | 说明 |
| --- | --- |
| `--lang en\|zh` | 界面语言，默认 `zh` |
| `--theme light\|dark\|system` | 主题，默认跟随系统 |
| `--width` / `--height` | 初始窗口逻辑尺寸，默认 1120 × 780 |
| `--soft` | 强制 CUI 软件渲染器（无 GPU / 远程桌面场景排查用） |
| `--about` | 启动时打开关于对话框（截图/演示用） |
| `--shot out.png` | 离屏渲染截图模式：渲染 `--frames` 帧后保存 PNG 并退出（转交 CUI 的 `CUI_SCREENSHOT`） |
| `--frames N` | 截图模式渲染帧数，默认 90（需配合 `--shot`） |

快捷键：`R` 刷新 · `T` 主题 · `L` 语言 · `F1` 关于。

## 数据来源

| 字段 | 来源 |
| --- | --- |
| 操作系统、主板、CPU、内存条、显卡、磁盘、网卡基础信息 | hwinfo |
| 内存类型（DDR4/DDR5…）、内存条插槽、频率 | WMI `Win32_PhysicalMemory`（SMBIOSMemoryType / ConfiguredClockSpeed） |
| CPU L2 / L3 缓存 | WMI `Win32_Processor`；L1 由 `GetLogicalProcessorInformationEx` 汇总 |
| 磁盘介质（SSD/HDD）与总线（NVMe/SATA） | WMI `MSFT_PhysicalDisk`（root\Microsoft\Windows\Storage） |
| 显卡显存（如 iGPU 128 MB） | DXGI `DXGI_ADAPTER_DESC1.DedicatedVideoMemory` |
| 网卡链路速率 | `GetIfEntry().dwSpeed`（过滤虚拟/WAN Miniport/回环等） |
| CPU 占用率、内存用量、磁盘余量、开机时长 | `GetSystemTimes` / `GlobalMemoryStatusEx` / `GetDiskFreeSpaceExW` / `GetTickCount64` |
| 系统英文名称 | 注册表 `ProductName` + 构建号（Windows 11 构建 ≥ 22000） |

## 目录结构

```text
xmake.lua           构建脚本（pcinfo 目标 + probe 诊断目标）
src/main.c          C11 编写的 CUI 界面：外壳、KPI、规格表、实时曲线、对话框、CLI
src/pc_info.h       C ABI 数据结构（PcSnapshot / PcLiveStats / Pc*Info）
src/hw_bridge.cpp   C++ 采集层到 C 结构体的边界转换（extern "C"）
src/hw_info.h/.cpp  C++17 采集层：hwinfo + Win32/WMI/DXGI/GetIfEntry + 格式化
src/probe.cpp       诊断工具，打印 hwinfo 原始数据（xmake build probe && xmake run probe）
src/win_live.c      窗口子类化：拖动/缩放窗口时保持实时刷新（WM_ENTERSIZEMOVE 定时器 + CUI live frame）
```

## 截图复现

```powershell
.\build\windows\x64\release\pcinfo.exe --lang zh --theme light --shot shot-light-zh.png --frames 90
.\build\windows\x64\release\pcinfo.exe --lang zh --theme dark  --shot shot-dark-zh.png  --frames 90
.\build\windows\x64\release\pcinfo.exe --lang en --theme light --shot shot-light-en.png --frames 90
.\build\windows\x64\release\pcinfo.exe --lang zh --theme light --about --shot shot-about-zh.png --frames 90
```

# OLED 实现前设计

> 本文档是 OLED 任务的 G2 门禁产物。用户已确认硬件层移植完成，本次进入 APP 层和 OLED HTML 课件同步实现。

## 1. 目标

基于用户已经移植完成的 OLED 硬件层，并参考 `D:/desktop/2027年CIMC培训/081501/APP/Driver/OLED` 中的 SSD1306 128×32 软件 I²C 能力，补齐当前 `APP_V1` 工程的应用封装并同步课件，遵守当前项目约定：

- `HardWare/OLED` 由用户现有移植代码负责 PB8/PB9 GPIO、软件 I²C、SSD1306 初始化、显存和通用绘制/显示接口，本次不修改。
- `Function/APP_OLED.c/.h` 负责用户可调用的初始化、清屏、按行显示和刷新封装。
- `Function.c` 只接入 APP OLED 初始化，不在调度框架中擅自加入未定义的业务页面状态机。
- 完成后将当前 OLED HTML 课件同步为实际接口和当前引脚，避免课件代码与工程代码漂移。

## 2. 现状调查证据

### 081501 源码

- `D:/desktop/2027年CIMC培训/081501/APP/Driver/OLED/OLED.h:15-24` 定义软件 I²C 引脚：`GPIOB GPIO_PIN_8` 为 SCL，`GPIOB GPIO_PIN_9` 为 SDA，并提供置位、复位和 SDA 读取宏。
- `D:/desktop/2027年CIMC培训/081501/APP/Driver/OLED/OLED.h:30-53` 暴露 OLED 初始化、I²C 字节传输、清屏、绘点、画线、画圆、字符、字符串、数字、汉字、图片和格式化显示接口。
- `D:/desktop/2027年CIMC培训/081501/APP/Driver/OLED/OLED.c` 共 533 行，包含 `OLED_GRAM[144][4]`、软件 I²C 起始/停止/ACK、SSD1306 初始化序列、128×32 页刷新和字库显示逻辑。
- `D:/desktop/2027年CIMC培训/081501/APP/Driver/OLED/OLEDfont.h` 共 602 行，包含 ASCII 和中文点阵数据；实现时直接复用其字库数据，不重新生成字模。
- `D:/desktop/2027年CIMC培训/081501/APP/Function/Function.c:24-30` 和 `D:/desktop/2027年CIMC培训/081501/APP/User/main.c:8-12` 证明 081501 的调用顺序是先 `OLED_Init()`，再清屏并显示启动页面。

### 当前工程

- `../Function/APP_OLED.c` 和 `../Function/APP_OLED.h` 当前文件长度均为 0，是预留入口。
- `.eide/eide.yml:24` 已登记用户移植的 `../HardWare/OLED/OLED.c`，`.eide/eide.yml:39` 已登记 `../Function/APP_OLED.c`，`.eide/eide.yml:119` 已加入 `../HardWare/OLED` 头文件路径。
- `../Function/Function.c:14-18` 当前任务表没有 OLED 业务任务；`../Function/Function.c:20-30` 当前系统初始化尚未调用 `APP_OLED_Init()`。
- `../HeaderFiles/HeaderFiles.h:21` 已包含 `OLED.h`，但还需要加入 `APP_OLED.h`。

## 3. 复用与新增决策

| 能力 | 决策 | 入口/理由 |
|---|---|---|
| PB8/PB9 软件 I²C 时序 | 复用并整理 | 复用 081501 `OLED.c` 的起始、停止、发送字节和 ACK 流程；当前板级引脚证据来自 081501 `OLED.h:15-24` |
| SSD1306 128×32 初始化序列 | 复用并整理 | 复用 081501 `OLED.c` 初始化命令；将注释和命名统一为当前 UTF-8 编码 |
| ASCII/中文点阵 | 复用 | 直接纳入 081501 `OLEDfont.h`，避免重新制作字模 |
| OLED 硬件层 | 新增 | 当前 `HardWare` 没有 OLED 目录；必须新增以遵守项目硬件/APP 分层 |
| APP OLED 封装 | 扩展 | 当前 `APP_OLED.c/.h` 是空文件；新增初始化、清屏、按行字符串/数字显示和刷新接口 |
| 具体业务页面 | 明确不在本次范围 | 用户尚未指定最终页面字段；先提供可复用 APP API，不把 ADC、KEY、RS485 状态强行耦合进 OLED 驱动 |
| I²C 硬件外设驱动 | 不采用 | 081501 明确采用 GPIO 模拟 I²C，且当前目标是按 081501 源库迁移；本次不改为 GD32 硬件 I²C |
| OLED DMA/中断刷新 | 不采用 | 源库为阻塞式软件 I²C，用户当前只要求从 081501 抽取 OLED 能力，不扩大到 DMA/中断重构 |

## 4. 拟实现接口

### HardWare/OLED（本次不修改）

- 初始化与电源：`OLED_Init()`、`OLED_DisplayOn()`、`OLED_DisplayOff()`。
- 缓冲区：`OLED_Clear()`、`OLED_Refresh()`。
- 绘制：`OLED_DrawPoint()`、`OLED_ClearPoint()`、`OLED_DrawLine()`、`OLED_DrawCircle()`。
- 显示：`OLED_ShowChar()`、`OLED_ShowString()`、`OLED_ShowNum()`、`OLED_ShowChinese()`、`OLED_ShowPicture()`。
- 方向/颜色：保留 081501 对应的反色和显示翻转能力。

本次以用户当前硬件层实际导出的 API 为准，不在 APP 任务中重复实现或修改硬件时序。

### Function/APP_OLED

- `APP_OLED_Init()`：调用底层 `OLED_Init()` 并显示固定启动信息，证明底层链路已打通。
- `APP_OLED_Clear()`：调用底层清屏接口。
- `APP_OLED_ShowLine8(row, text)`：按 0～3 行写入 6×8 ASCII 字符。
- `APP_OLED_ShowLine16(row, text)`：按 0～1 行写入 8×16 ASCII 字符。
- `APP_OLED_ShowNumber(x, y, value, digits, size)`：复用底层数字显示接口。
- `APP_OLED_Refresh()`：由应用决定何时把显存提交到屏幕。

本次不新增 `APP_OLED_Task()` 到任务表，避免在未确认业务页面和刷新周期前，把 OLED 阻塞刷新强行放入调度器；后续如果确定显示页面，再单独设计页面状态机和刷新策略。

## 5. 影响范围

本次预计修改/新增：

1. `../Function/APP_OLED.c`
2. `../Function/APP_OLED.h`
3. `../HeaderFiles/HeaderFiles.h`
4. `../Function/Function.c`
5. `D:/desktop/2027年CIMC培训/HTML+Markdown/嵌入式开发12：Oled/HTML/index.html`
6. `D:/desktop/2027年CIMC培训/HTML+Markdown/00_课程总览/HTML/assets/lecture-guide.js`
7. 本任务归档文档

不修改：用户当前 `HardWare/OLED` 硬件移植文件、`081501` 源文件、其他外设底层、KEY/LED/UART/ADC/DAC 实现、Markdown 源文件和参考课件目录。

## 6. 主要风险与应对

| 风险 | 应对 |
|---|---|
| PB8/PB9 与当前板卡不一致 | 先以 081501 源码作为当前已知引脚依据；烧录后用示波器/逻辑分析仪确认 SCL/SDA 波形 |
| 软件 I²C 阻塞调度器 | 本次不注册 OLED 任务；应用自行决定刷新时机 |
| ACK 异常导致初始化卡住 | 保留超时退出和 STOP，静态检查循环有退出条件；硬件验收时检查上拉和供电 |
| 字库占用 Flash | 直接复用已有字库，构建后检查代码/只读数据占用 |
| 源库显示方向或屏幕尺寸差异 | 先按 128×32 初始化和 4 页刷新实现，烧录后用清屏、边界点和固定字符串验收 |
| 课件与代码接口漂移 | 代码编译通过后同步 OLED HTML，并以当前工程接口为准 |

## 7. 验收标准

### 静态验收

- `HardWare/OLED` 下存在 `.c/.h/OLEDfont.h`，所有新增文本为 UTF-8。
- `APP_OLED.c/.h` 不为空，且只调用 OLED 硬件接口，不直接操作 PB8/PB9 寄存器。
- `APP_OLED.c/.h` 与当前用户移植的 OLED 硬件 API 一致。
- `HeaderFiles.h`、`Function.c` 的包含和初始化顺序无循环/重复错误。
- 代码中不存在 OLED 显存越界索引和无退出条件的 ACK 等待循环。

### 编译与运行验收

- 使用当前工程 ARMCC 构建命令完成全量编译和链接，错误数为 0。
- 上电后 OLED 完成初始化并显示启动信息。
- 清屏后显示固定 ASCII 字符串，字符位置和页面边界正确。
- 用逻辑分析仪确认 PB8/PB9 出现软件 I²C 起始、地址 `0x78`、控制字节、数据和停止时序。
- 后续由用户在板卡上确认实际屏幕方向、字库显示和最终业务页面。

## 8. 待用户确认

用户确认原话：“我完成了OLED的硬件移植，你为我写入APP端的东西，然后直接为我去进行一下HTML课件的更改”。本次按“APP 封装 + OLED HTML 同步”的范围进入实现。

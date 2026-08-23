# USART1 RS485 初始化实现前设计

## 文档定位

- 类型：实现前设计
- 来源需求：用户要求初始化 USART1 作为 RS485 接口，沿用 USART0 的代码风格，并使用原理图对应的 DE 电平切换引脚。
- 关联工程：`APP_V1`
- 复杂度：中
- 状态：已实施
- 最后更新：2026-08-20

## 一、当前理解

本次先在现有 `HardWare/USART` 模块中增加 USART1 的 RS485 基础初始化，使 USART1 使用与 USART0 一致的 8N1、无硬件流控配置，并配置原 `081501` 工程使用的 RS485 引脚：PA2 为 TX、PA3 为 RX、PA1 为 DE/方向控制。系统初始化阶段调用 `USART1_Init()`，初始化后 DE 保持接收电平。

本设计将“初始化与 DE 电平控制”作为本次范围。USART1 的 RX DMA、空闲中断、T3.5 定时、协议缓存、协议解析和完整 RS485 发送流程暂不加入，除非用户确认扩展范围。

## 二、复杂度判定

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 否 | 当前预计修改 `USART.h`、`USART.c`、`Function.c` 共 3 个文件。 |
| H2 改数据库结构 | 否 | 嵌入式工程，不涉及数据库。 |
| H3 新增/改对外接口 | 是 | 将新增 `USART1_Init()` 与 DE 控制接口。 |
| H4 涉及权限/鉴权 | 否 | 不涉及。 |
| H5 涉及资金/订单/库存 | 否 | 不涉及。 |
| H6 改公共模块 | 是 | `USART.h` 由 `HeaderFiles.h` 汇总，且被 USART 初始化、APP UART 和函数层使用。 |
| H7 引入新依赖 | 否 | 复用现有 GD32 标准外设库。 |
| H8 跨端协同 | 否 | 不涉及前后端或多服务。 |
| H9 改构建/部署/CI | 否 | 当前 USART.c 已登记在 EIDE/Keil 工程中，不需新增构建项。 |
| H10 业务口径不明 | 是 | “与 USART0 相同”是否包含 TX DMA 和发送接口尚未明确。 |

- 命中条数：4
- 判定结果：中
- 是否存在用户确认降级：否

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|--------|------|------|
| 当前 USART0 引脚 | PA9 TX、PA10 RX、AF7 | `HardWare/USART/USART.h:8-15`、`HardWare/USART/USART.c:56-85` |
| 当前 USART0 配置 | 115200 默认波特率、8 位数据、无校验、1 位停止位、无硬件流控 | `HardWare/USART/USART.h:6`、`HardWare/USART/USART.c:73-83` |
| 当前 USART0 TX DMA | DMA1 CH7、`DMA_SUBPERI4` | `HardWare/USART/USART.c:3-5`、`HardWare/USART/USART.c:26-53` |
| 当前 USART1 | 当前 APP_V1 的 USART 模块未定义 USART1 或 RS485 DE 接口 | 搜索 `USART1|RS485|DE|DIR` 覆盖 `HardWare/USART`、`Function`、`HeaderFiles`，当前命中仅为 0 个 USART1/RS485 实现接口。 |
| 原 RS485 引脚 | PA2 TX、PA3 RX、PA1 DE/方向控制 | `081501/APP/Driver/USART/USART.h:28-32`、`081501/APP/Function/APP_Usart.h:21-23` |
| 原 DE 电平 | PA1 低电平接收，发送时拉高，发送完成后拉低 | `081501/APP/Driver/USART/USART.c:195-197`、`081501/APP/Driver/USART/USART.c:316-335` |
| 当前初始化入口 | `System_Init()` 调用 USART0、LED、KEY 和 APP KEY 初始化 | `Function/Function.c:20-29` |
| 工程登记 | `HardWare/USART/USART.c` 已登记在 EIDE 和 Keil 工程 | `.eide/eide.yml:21`、`Epiphany_GD32_CIMC.uvprojx:418-420` |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口 | 本次处理 | 若新增，为何不能复用 |
|----------|--------------------|----------|----------|---------------------|
| 前端组件 / 页面模式 | 否 | 不涉及 | 不涉及 | 不涉及。 |
| 共享状态 / hooks / 工具函数 | 是 | `HardWare/USART/USART.c/.h` | 扩展 | USART0 和 USART1 属于同一 GD32 USART 硬件模块，复用现有初始化风格和接口边界。 |
| 后端 Service / Mapper | 否 | 不涉及 | 不涉及 | 不涉及。 |
| 权限 / 审计 / 异常 / 日志 | 否 | 不涉及 | 不涉及 | 不涉及。 |
| 数据库脚本 / 测试数据 | 否 | 不涉及 | 不涉及 | 不涉及。 |
| 文档模板 / 流程文档 | 是 | `docs/历史档案/任务归档/` | 复用 | 使用现有任务归档格式。 |

## 五、设计方案

### 5.1 推荐方案

在现有 `USART.c/.h` 中增加 USART1 的独立宏和初始化函数：

1. 定义 `USART1_BAUDRATE_DEFAULT`，默认沿用 USART0 的 115200。
2. 定义 `USART1_GPIO_PORT=GPIOA`、`USART1_TX_PIN=GPIO_PIN_2`、`USART1_RX_PIN=GPIO_PIN_3`、AF7。
3. 定义 `RS485_DE_PORT=GPIOA`、`RS485_DE_PIN=GPIO_PIN_1`。
4. `USART1_Init()` 配置 GPIOA、USART1、PA2/PA3 复用、PA1 推挽输出，并将 PA1 初始化为低电平接收状态。
5. USART1 使用 8 位数据、无校验、1 位停止位、关闭 RTS/CTS，与当前 USART0 保持一致。
6. `Function.c:System_Init()` 在 USART0 初始化后调用 `USART1_Init()`。
7. 提供 `RS485_DE_SetTransmit()` 和 `RS485_DE_SetReceive()`，只负责切换 DE，不在本轮实现协议和复杂发送流程。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 直接复制 `081501/APP/Driver/USART/USART.c` 的完整 USART1 实现 | 一次加入 RX DMA、USART 空闲中断、TIMER6 T3.5、RS485 缓冲区和协议发送 | 超出“先初始化”的范围，会把尚未确认的接收缓存和协议边界带入当前 APP_V1。 |
| 复用 USART0 的 PA9/PA10 或 DMA1 CH7 | USART1 继续占用 USART0 引脚或共享 TX DMA配置 | 与原 RS485 引脚映射冲突，也会破坏现有 USART0 功能。 |

### 5.3 复用与新增边界

- 本次复用：现有 `USART0_Init()` 的 GPIO、8N1、无硬件流控配置顺序；现有 `USART.h/.c` 硬件层；现有 `System_Init()` 初始化入口。
- 本次扩展：在同一 USART 硬件模块中增加 USART1 和 RS485 DE 控制。
- 本次新增：`USART1_Init()`、`RS485_DE_SetTransmit()`、`RS485_DE_SetReceive()` 及对应宏定义。
- **明确不做：** USART1 RX DMA、USART1 TX DMA、USART1 空闲中断、DMA 中断、TIMER6 T3.5、环形缓存、RS485 协议解析、APP_RS485 业务任务和 HTML 课件同步。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| 前端页面 | 否 | 本轮不修改 HTML。 |
| 后端接口 | 否 | 不涉及。 |
| 数据库 | 否 | 不涉及。 |
| 权限 | 否 | 不涉及。 |
| 脚本 / 配置 | 否 | USART.c 已在 EIDE/Keil 登记，不新增工程文件。 |
| 项目文档 | 是 | 增加实现前设计和完成后的任务归档。 |
| API 文档 | 否 | 本轮不同步 HTML，待接口确认后再更新。 |
| 流程文档 | 否 | 不涉及。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| DE 有效电平判断错误 | 板上收发器为低有效，但沿用原工程高有效假设 | RS485 方向相反，无法正常发送 | 依据原 `081501` PA1 代码先定义高电平发送、低电平接收；上板后测 PA1 电平确认。 |
| USART1 引脚复用错误 | PA2/PA3 的 AF 或原理图映射与芯片封装不一致 | USART1 无波形或输入无效 | 复用 AF7，并在编译后进行板级 PA2/PA3 波形测试。 |
| 初始化时启用未实现的 DMA/中断 | 直接复制原 USART1 完整实现 | 引入未登记的中断、缓存和定时器依赖 | 本轮只做 USART1 基础初始化和 DE 控制。 |

- **回滚方案：** 仅回滚 `USART.h`、`USART.c`、`Function.c` 中本次新增的 USART1/DE 代码；保留现有 USART0 初始化和 TX DMA 实现。

## 八、验收标准

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| 功能验收 | 使用 GD32F470 头文件环境对 `USART.c`、`Function.c` 执行 GCC 语法检查，并静态检查 USART1 和 DE 宏/函数 | 语法检查通过；PA2/PA3/PA1 定义与设计一致 | 两个文件语法检查通过；静态检查确认 USART1 使用 PA2/PA3、DE 使用 PA1 | ✅ |
| 数据验收 | 读取 USART1 初始化配置 | 115200、8N1、无 RTS/CTS，DE 默认接收电平 | `USART1_Init()` 使用 115200、8N1、关闭 RTS/CTS，并调用 `RS485_DE_SetReceive()` | ✅ |
| 权限验收 | 不适用 | 不涉及权限 | 不适用 | ✅ |
| 文档验收 | 检查本设计和任务归档 | 记录实现边界与实测未覆盖项 | 已更新本设计并新增 USART1/RS485 初始化任务归档 | ✅ |

## 九、实现前结论

- [x] 可以进入实现，用户已确认“与 USART0 相同”按本设计解释为同样的 USART0 基础初始化参数；TX DMA/RS485 完整发送另行处理。
- [ ] 需要先补充调查。
- [x] 用户已确认本轮只做初始化和 DE 控制。
- [ ] 需要拆分成多个任务。
- [x] 用户已确认进入实现：“好了开始吧”。

## 十、实现完成与 G3 结果

- 用户已确认进入实现，完成以下修改：
  - `HardWare/USART/USART.h` 增加 USART1 的默认波特率、PA2/PA3 引脚和 PA1 DE 宏定义。
  - `HardWare/USART/USART.c` 增加 `USART1_Init()`，配置 USART1 为 115200、8N1、无硬件流控并开启收发。
  - `HardWare/USART/USART.c` 增加 `RS485_DE_SetTransmit()` 和 `RS485_DE_SetReceive()`，分别将 PA1 置高和置低。
  - `Function/Function.c` 在系统初始化阶段调用 `USART1_Init()`；初始化结束后 DE 保持低电平接收状态。
- 静态检查结果：PA2 为 USART1_TX，PA3 为 USART1_RX，均使用 AF7；PA1 为推挽输出 DE；`RCU_USART1`、`USART1`、`GPIO_PUPD_NONE` 和 `GPIO_AF_7` 均存在于当前 GD32F470 标准外设库。
- 语法检查结果：`USART.c` 和 `Function.c` 在当前工程头文件与宏定义下通过 GCC `-fsyntax-only` 检查。
- 警告说明：USART.c 仍保留原 USART0 DMA 的 32 位地址转换警告；本次新增 USART1 代码没有产生新的警告。
- 未完成项：尚未进行 Keil/EIDE 完整链接构建，也尚未烧录目标板实测 PA1、PA2、PA3 电平和波形；USART1 DMA、发送封装、接收中断和 RS485 协议层不在本次范围。

### 10.1 回滚边界

如需回滚，只需删除 `USART.h`、`USART.c`、`Function.c` 中本次新增的 USART1/DE 代码；现有 USART0 初始化、轮询收发和 TX DMA 保持不变。

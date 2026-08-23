# APP 用户运行层补全（实现前设计）

> 本文档是本次 APP 层补全的 G2 门禁产物。

## 文档定位

- 类型：实现前设计
- 来源需求：将 APP 用户运行函数补充完整，并遵守 `HardWare` 只放硬件、`Function/APP_*` 只放用户运行逻辑的分层约定。
- 关联课件：`D:/desktop/2027年CIMC培训/HTML课件/嵌入式开发08：Key与Easy_Button库/index.html`
- 复杂度：中
- 状态：已实施
- 最后更新：2026-08-19

## 一、当前理解

当前工程已经有 `Function/APP_KEY.c/.h`、`APP_LED.c/.h` 占位文件，但 APP 逻辑尚未完整归位：`APP_KEY.c/.h` 文件长度为 0，`APP_LED.c` 目前重复实现了直接写 GPIO 的 `led_disp()`，而 LED 心跳 `led_task()` 仍在 `Function.c` 中。工程源码范围内未检索到 ebtn 实现或头文件，用户已明确不使用 ebtn。

本次推荐补齐不依赖第三方库的 APP 用户运行层：使用按键实例结构体和事件结构体实现 20 ms 消抖、500 ms 长按、300 ms 双击间隔、两键及以上组合键识别；按 10 ms 周期运行 Key 状态机，按 500 ms 周期运行 LED 心跳。对于不启用长按、双击、组合键的简单模式，改用连续采样计数消抖，不使用毫秒计时差值。硬件 GPIO 初始化和原始读取继续留在 `HardWare/KEY`、`HardWare/LED`；`Function.c` 只保留系统初始化和调度表，不保留具体 APP 任务函数实现。

课件边界需要明确：`key_process_simple()` 只比较当前值和上次值，课件在 `index.html:90` 明确说明该方法“完全没有考虑按键抖动”；课件真正给出的消抖参数位于 ebtn 示例的 `index.html:238-250`，是基于时间的消抖。因此本设计中的“非计时消抖”是基于课件状态比较思路增加的连续采样确认，不是课件中现成的代码。

## 二、复杂度判定（G1）

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 是 | 计划修改/补充 `../Function/APP_KEY.c`、`APP_KEY.h`、`APP_LED.c`、`APP_LED.h`、`Function.c`、`../HardWare/LED/LED.c`、`LED.h`、`Epiphany_GD32_CIMC.uvprojx`，共 8 个文件。 |
| H2 改数据库结构 | 否 | 本次只修改嵌入式 C 任务和 GPIO 驱动边界，不涉及数据库。 |
| H3 新增/改对外接口 | 否 | 新增的是工程内部 C 函数，不是网络对外 API。 |
| H4 涉及权限/鉴权 | 否 | 不涉及权限、认证或身份逻辑。 |
| H5 涉及资金/订单/库存 | 否 | 不涉及业务数据。 |
| H6 改公共模块 | 是 | `Function.c` 是系统调度公共入口；`LED.h`、`KEY.h` 和 APP 头文件会被工程聚合头或调度器复用。 |
| H7 引入新依赖 | 否 | 推荐方案不引入 ebtn 或其他第三方库，复用现有 GD32 GPIO 和 SysTick。 |
| H8 跨端协同 | 否 | 只修改单片机 C 工程。 |
| H9 改构建/部署/CI | 是 | 当前 Keil 工程的 Function 组只登记 `Function.c`，需要登记 `APP_KEY.c`、`APP_LED.c`；构建配置会发生变化。 |
| H10 业务口径不明 | 是 | 用户已明确“不使用 ebtn”，并补充简单模式不使用计时消抖；但课件没有现成的非计时消抖代码，连续采样次数和简单/复杂模式切换方式仍需确认。 |

- 命中条数：4（H1、H6、H9、H10）
- 判定结果：中等，进入 G2 设计确认。
- 用户确认降级：否。

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|--------|------|------|
| APP 占位文件 | `APP_KEY.c`、`APP_KEY.h` 文件长度为 0；`APP_LED.c` 有 16 行实现，`APP_LED.h` 为空 | `Get-ChildItem ..\Function` 输出：`APP_KEY.c 0`、`APP_KEY.h 0`、`APP_LED.c 585`、`APP_LED.h 0`。 |
| LED 运行函数位置 | `led_task()` 在 `Function.c:45-52`，调度表在 `Function.c:12-16`；`APP_LED.c:4-16` 直接实现 `led_disp()` | 当前工程源码位置证据。 |
| Key 硬件入口 | `KEY.h:28-34` 提供 `Key_Init()`、`key_read_raw()`、`key_is_pressed()` | 已完成的 Key 硬件底层。 |
| 课件按键时间参数 | 课件 ebtn 示例给出 20 ms 按下/释放消抖、50 ms 最短单击、500 ms 单击最长按下、300 ms 连击间隔、500 ms 长按周期 | `index.html` 约第 236-252 行。 |
| 课件简单方法边界 | `key_process_simple()` 只做前后状态比较，课件明确声明不考虑按键抖动 | `index.html:80-90、97-121`。 |
| 课件事件概念 | 课件描述按下、释放、单击、长按和组合键事件 | `index.html` 约第 179-210、255-268、300-360 行。 |
| ebtn 工程依赖 | 在工程 `APP_V1` 的 `*.c/*.h/*.yml/*.uvprojx` 范围搜索 `ebtn|EBTN`，0 命中 | `rg -n -S "ebtn|EBTN" .. -g "*.c" -g "*.h" -g "*.yml" -g "*.uvprojx"`，0 命中。 |
| Keil APP 登记 | Keil Function 组当前只登记 `Function.c`，未登记 `APP_KEY.c`、`APP_LED.c` | `Epiphany_GD32_CIMC.uvprojx:418-425`。 `.eide/eide.yml:24-28` 已登记两个 APP 文件。 |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口（具体路径） | 本次处理 | 若新增，为何不能复用 |
|----------|--------------------|---------------------|----------|---------------------|
| APP 调度框架 | 是 | `../Function/Function.c`、`../User/systick.c` | 扩展 | |
| LED 硬件输出 | 是 | `../HardWare/LED/LED.c`、`LED.h` | 复用并纠正边界 | |
| Key 原始输入 | 是 | `../HardWare/KEY/KEY.c`、`KEY.h` | 复用 | |
| 按键事件状态机 | 否 | 工程源码搜索 `APP_KEY_BUTTON_T|APP_KEY_EVENT_T|key_process_simple`，0 命中 | 新增 | 当前工程没有 APP 按键状态层；硬件层只提供原始读取，不能替代长按、双击和组合键状态机。 |
| 连续采样消抖 | 否 | 工程源码搜索 `sample_count|stable_count|debounce_count`，0 命中 | 新增 | 课件简单方法没有真正消抖，硬件层也不应承担采样确认；需要在 APP 简单模式中新增按键实例计数状态。 |
| ebtn 事件层 | 否 | 工程 `APP_V1` 源码搜索 `ebtn|EBTN`，0 命中 | 不涉及 | 用户已明确不使用 ebtn，本次使用工程内自有结构体状态机。 |

## 五、设计方案

### 5.1 推荐方案

1. 在 `APP_KEY.h` 定义按键状态枚举、按键实例结构体 `APP_KEY_BUTTON_T`、事件结构体 `APP_KEY_EVENT_T`、事件类型、时间参数宏和连续采样次数宏。每个按键实例保存稳定状态、原始状态、采样计数、消抖时间、按下起始时间、点击次数、上次释放时间、长按上报状态和组合状态。
2. 在 `APP_KEY.c` 建立 4 个按键实例和固定长度事件环形队列。`APP_Key_Task()` 每 10 ms 调用一次状态机：先读取 `key_read_raw()`/`key_is_pressed()`，再完成消抖、按下/释放、单击/双击、长按和组合键事件生成。
3. 采用课件示例时间参数：消抖 20 ms、最短单击 50 ms、双击最大间隔 300 ms、长按阈值 500 ms。单击事件延迟到 300 ms 窗口结束后确认；第二次点击在窗口内释放时生成双击并取消单击。
4. 组合键采用稳定按下的位图识别：两个或以上按键同时稳定按下时生成一次 `APP_KEY_EVENT_COMBO`，事件携带 `key_mask`；组合期间不再为参与组合的按键生成单击/双击/长按事件，释放后清除组合状态。
5. 提供 `APP_Key_GetEvent()` 供其他 APP 用户函数非阻塞取出事件；事件队列满时丢弃最旧事件并保留最新事件，避免按键任务阻塞。
6. `APP_LED.c/.h` 实现 `APP_LED_Task()`，保留现有 500 ms LED1 心跳行为；`led_disp()` 作为直接 GPIO 输出函数归回 `HardWare/LED/LED.c`，避免 APP 文件直接承担底层 GPIO 访问。
7. `Function.c` 只注册 `{APP_Key_Task, 10U, 0U}` 和 `{APP_LED_Task, 500U, 0U}`，并在 `System_Init()` 完成 `Key_Init()` 后调用 `APP_Key_Init()`；删除其中的 `led_task()` 函数实现。
8. 增加简单模式入口：当关闭长按/双击/组合键时，`APP_Key_Task()` 只执行连续采样消抖；同一按键连续 `APP_KEY_DEBOUNCE_SAMPLES` 次读到相同原始状态后，才更新稳定状态并生成按下/释放事件。默认取 3 次，依赖现有 10 ms 调度次数，不读取系统毫秒计数。
9. 将 `APP_KEY.c`、`APP_LED.c` 登记到 Keil Function 组；保留 `.eide/eide.yml` 现有 APP 文件登记。不引入 ebtn。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 只实现课件四行 XOR 代码 | 只提供当前/上次状态和按下/释放标志 | 无法识别长按、双击和组合键，不满足本次用户明确需求。 |
| 把课件四行 XOR 代码称为消抖 | 直接把前后状态比较当成按键消抖 | 课件自身明确说明该代码不考虑按键抖动；会在机械触点抖动时产生误触发。 |
| 在本次 APP 中直接接入 ebtn | 新增 ebtn 源码/头文件、参数表、事件回调和组合键初始化 | 工程搜索 ebtn 为 0 命中，用户已明确不使用 ebtn。 |
| 把 `led_disp()` 留在 APP_LED.c | APP 任务和 GPIO 写寄存器混在同一文件 | `led_disp()` 是硬件输出访问，应由 HardWare 层提供；APP 只调用它完成运行逻辑。 |
| 在 APP_KEY 中直接控制 LED | 按键事件生成后立即改 `ucLed` | 用户尚未指定 KEY 到 LED 的业务映射；APP_KEY 只输出事件，其他 APP 再决定业务动作。 |

### 5.3 复用与新增边界

- 本次复用：`Key_Init()`、`key_read_raw()`、`key_is_pressed()`、`LED_Init()`、`led_disp()`、SysTick 1 ms 时基和现有调度循环。
- 本次扩展：调度表注册 APP 任务；将 LED 直接 GPIO 输出归回硬件层。
- 本次新增：`APP_KEY.c/.h` 的结构体事件状态机、简单模式连续采样消抖和 `APP_LED.c/.h` 的 LED 用户任务。
- **明确不做：** 不引入 ebtn，不在 APP_KEY 内编写具体 KEY→LED 业务规则，不修改 HTML/Markdown 课件。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| APP 用户运行层 | 是 | `../Function/APP_KEY.c/.h`、`APP_LED.c/.h`。 |
| 调度器 | 是 | `../Function/Function.c` 的任务表和 LED 任务实现位置。 |
| 按键事件接口 | 是 | `APP_KEY.h` 提供结构体事件和 `APP_Key_GetEvent()`，供后续 APP 用户函数读取。 |
| LED 硬件层 | 是 | `../HardWare/LED/LED.c/.h` 的 `led_disp()`/任务声明边界。 |
| Key 硬件层 | 否 | 只复用已完成的 Key 原始输入接口，不改引脚映射。 |
| 构建配置 | 是 | `Epiphany_GD32_CIMC.uvprojx` 增加两个 APP 源文件。 |
| HTML/Markdown | 否 | 课件只作为实现规格，不修改文档。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| 事件阈值不符合使用习惯 | 用户需要不同于课件示例的消抖、双击或长按时间 | 事件触发时机不符合预期 | 将阈值集中定义在 `APP_KEY.h`，后续只改宏即可调整。 |
| 组合键与单键事件重复 | 组合期间仍按单键累计点击或长按 | 一次组合操作产生多类冲突事件 | 组合识别后屏蔽参与组合按键的 CLICK/DOUBLE/LONG，释放后复位。 |
| 事件队列满 | APP 用户函数读取事件不及时 | 旧事件丢失 | 队列固定长度并丢弃最旧事件，任务不阻塞；通过队列计数可观察溢出。 |
| 简单模式采样频率变化 | 调度器 10 ms 周期改变 | 相同采样次数对应的实际消抖时长改变 | 简单模式只保证“连续 N 次一致”，不把 N 次换算成毫秒；需要稳定时间时切换到复杂模式的时间状态机。 |
| APP 任务未加入 Keil | 只更新 `.eide/eide.yml` 未更新 `.uvprojx` | Keil 构建不包含 APP 代码 | 同时登记 Keil Function 组，并通过 map 检查 APP 符号。 |
| 用户业务动作未定义 | 未指定按键控制哪个 LED/外设 | 擅自增加错误业务行为 | 本次只输出结构体事件，不增加 KEY→LED 业务映射。 |

- 回滚方案：恢复 `Function.c`、`LED.c/.h`、Keil 工程配置，删除/清空本次新增 APP 实现；保留已完成的 `HardWare/KEY` 底层和现有用户文件，不回滚用户已有 APP 占位文件之外的改动。

## 八、验收标准（G3 计划）

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| APP 文件验收 | 检查 `APP_KEY.c/.h`、`APP_LED.c/.h` | APP 文件包含用户运行逻辑，硬件 GPIO 访问不重复实现 | 已实现结构体状态机、事件队列、APP LED 任务；`led_disp()` 位于 `HardWare/LED/LED.c` | ✅ |
| 按键状态验收 | 静态检查结构体、时间阈值和状态转移 | 每个按键有独立状态；消抖 20 ms、长按 500 ms、双击间隔 300 ms | `APP_KEY_BUTTON_T` 保存状态；宏定义阈值为 20/500/300 ms | ✅ |
| 简单消抖验收 | 将 `APP_KEY_ENABLE_ADVANCED_EVENTS` 临时设为 0 后执行 Keil 构建 | 连续采样分支参与编译且构建无错误/警告，不读取系统毫秒计时 | 简单模式构建 `0 Error(s), 0 Warning(s)`；随后已恢复为 1 | ✅ |
| 事件验收 | 静态检查事件枚举、队列、组合屏蔽逻辑 | 支持 PRESS、RELEASE、CLICK、DOUBLE_CLICK、LONG_PRESS、COMBO | `APP_KEY_EVENT_T`、固定 8 项队列及组合键屏蔽逻辑已实现 | ✅ |
| 调度验收 | 检查任务表并执行 Keil 构建 | APP_Key_Task 为 10 ms，APP_LED_Task 为 500 ms；构建成功 | `Function.c` 注册 10 ms/500 ms；高级模式构建 `0 Error(s), 0 Warning(s)` | ✅ |
| 符号验收 | 检查 map/listing | 能看到 APP_Key_Task、APP_Key_GetEvent、APP_LED_Task 和事件状态机符号 | map 中可见 `APP_Key_Init`、`APP_Key_Task`、`APP_LED_Task` 及 `app_key_update_*` | ✅ |
| 硬件验收 | 上板按下/释放 KEY1～KEY4 | APP 层产生对应事件 | 尚未烧录上板验证 | ⬜ |

## 九、实现前结论

- [x] 已完成 G1 复杂度判定。
- [x] 已完成工程现状调查和能力地图核对。
- [x] 已形成 APP 分层和调度方案。
- [x] 用户已确认进入实现：“进行吧”。
- [x] 已实现复杂模式结构体状态机和简单模式连续采样计数消抖。

## 十、实现完成与 G3 结果

- 实现文件：`../Function/APP_KEY.c`、`APP_KEY.h`、`APP_LED.c`、`APP_LED.h`。
- 调度接入：`../Function/Function.c` 注册 `APP_Key_Task`（10 ms）和 `APP_LED_Task`（500 ms），并在系统初始化中调用 `APP_Key_Init()`。
- 硬件边界：`led_disp()` 已归回 `../HardWare/LED/LED.c`；APP_LED 只保留 LED 心跳运行函数。
- 高级模式：默认 `APP_KEY_ENABLE_ADVANCED_EVENTS=1U`，支持消抖、单击、双击、长按和组合键事件。
- 简单模式：将宏设为 `0U` 时，按键连续 3 次采样一致才更新状态，不调用 `get_system_ms()`。
- 构建结果：Keil 构建 `0 Error(s), 0 Warning(s)`；程序大小为 `Code=1872 RO-data=460 RW-data=52 ZI-data=1140`。
- 未完成项：尚未进行实际硬件上板按键序列验证。

## 十一、081501 原始 PE 按键映射恢复补充设计

### 11.1 用户确认与现状证据

- 用户确认原话：“是将按键换为原来的PE啊，在我的081501工程文件夹里有”。
- `D:/desktop/2027年CIMC培训/081501/APP/Driver/KEY/key.c:3` 定义 `KEY_NUM=5U`，注释为 `PE7-PE11共5个普通按键`。
- `D:/desktop/2027年CIMC培训/081501/APP/Driver/KEY/key.c:25-31` 定义普通按键引脚为 `GPIO_PIN_7`、`GPIO_PIN_8`、`GPIO_PIN_9`、`GPIO_PIN_10`、`GPIO_PIN_11`。
- `D:/desktop/2027年CIMC培训/081501/APP/Driver/KEY/key.c:36-40` 使用 `RCU_GPIOE`、`GPIOE` 和 `GPIO_PUPD_PULLUP` 初始化 PE7～PE11。
- `D:/desktop/2027年CIMC培训/081501/APP/Driver/KEY/key.c:162-171` 将 PA0 单独用于 `Key6_ExtiInit()` 唤醒路径；本次不把 PA0 纳入普通 APP_KEY 五键模型。
- 变更前当前工程 `../HardWare/KEY/KEY.h:6-25` 曾是 `KEY_COUNT=4U`、PB0/PB1/PB2/PA0；本次已恢复为五个 PE 普通按键。

### 11.2 复杂度重新判定（G1）

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 是 | 变更涉及 `HardWare/KEY/KEY.h`、`KEY.c`、`Function/APP_KEY.h`、`APP_KEY.c`、KEY Markdown/HTML、能力地图、任务归档，超过 5 个文件。 |
| H2 改数据库结构 | 否 | 不涉及数据库。 |
| H3 新增/改对外接口 | 否 | 保持 `Key_Init()`、`key_read_raw()`、`key_is_pressed()` 接口名，仅扩展按键编号范围。 |
| H4 涉及权限/鉴权 | 否 | 不涉及权限。 |
| H5 涉及资金/订单/库存 | 否 | 不涉及业务数据。 |
| H6 改公共模块 | 是 | `KEY.h/.c` 被 `APP_KEY` 和聚合头文件复用，属于硬件公共入口。 |
| H7 引入新依赖 | 否 | 复用现有 GD32 GPIO 和 APP 状态机，不引入 ebtn。 |
| H8 跨端协同 | 否 | 只改嵌入式工程和本地课件。 |
| H9 改构建/部署/CI | 否 | 文件仍在现有工程组中，不新增构建文件。 |
| H10 业务口径不明 | 否 | 081501 明确定义普通按键为 PE7～PE11，PA0 为独立 Key6 唤醒。 |

- 命中条数：2（H1、H6）。
- 判定结果：中等，复用现有能力并执行实现。
- 用户确认：是，依据用户当前消息和 `081501/APP/Driver/KEY/key.c` 的原始代码证据。

### 11.3 G2 能力复用与设计

- 复用：现有 `HardWare/KEY` 原始读取接口、`APP_KEY_BUTTON_T` 状态结构体、事件队列、长按/双击/组合键状态机、10 ms 调度任务。
- 扩展：`KEY_COUNT` 从 4 扩展为 5，新增 `KEY5_ID` 和 `APP_KEY_MASK5`，将硬件端口统一为 GPIOE 的 PE7～PE11。
- 明确不做：不保留 PB0/PB1/PB2/PA0 普通键映射；不把 PA0 Key6 唤醒 EXTI 纳入普通 APP_KEY；不修改 LED 逻辑；不引入 ebtn。
- 主要风险：五键与旧四键事件编号兼容范围扩大；课程文档中旧的 PB/PA 映射必须全部替换，避免下载后按键号与课件不一致。
- 验收：静态检查 PE7～PE11 和 `KEY_COUNT=5U`；编译高级模式与简单模式均为 0 Error/0 Warning；HTML/Markdown 不再把 PB0/PB1/PB2/PA0 作为当前普通按键实现。

### 11.4 本次实现与 G3 结果

- 硬件映射已完成：`../HardWare/KEY/KEY.h/.c` 使用 GPIOE 的 PE7、PE8、PE9、PE10、PE11，`KEY_COUNT=5U`，新增 KEY5 原始读取分支。
- APP 映射已完成：`APP_KEY_BUTTON_T` 数组继续按 `KEY_COUNT` 自动扩展为五个实例，结构体事件状态机、组合键掩码和简单消抖分支无需复制实现。
- 课件已同步：Key 的 HTML 与 Markdown 均更新为 PE7～PE11，并明确 PA0 仅属于 081501 的独立 Key6 唤醒 EXTI，不属于普通 APP_KEY。
- 高级模式构建：`0 Error(s), 0 Warning(s)`，`Code=2372 RO-data=460 RW-data=56 ZI-data=1160`。
- 简单模式构建：临时将 `APP_KEY_ENABLE_ADVANCED_EVENTS` 设为 `0U` 验证，`0 Error(s), 0 Warning(s)`，`Code=1868 RO-data=460 RW-data=52 ZI-data=1156`；源码已恢复为 `1U`。
- G3 结论：代码、课件和构建验收通过；尚未替代实物上板验证，仍需在目标板上逐一确认 PE7～PE11 的电平和按键事件。

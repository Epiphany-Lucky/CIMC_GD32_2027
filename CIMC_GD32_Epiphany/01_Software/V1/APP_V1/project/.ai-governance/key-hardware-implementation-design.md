# Key 硬件底层（实现前设计）

> 本文档是本次 Key 硬件底层实现的 G2 门禁产物。

## 文档定位

- 类型：实现前设计
- 来源需求：按照 `嵌入式开发08：Key与Easy_Button库` 课件的按键对应关系，只实现 Key 硬件底层，并遵守“HardWare 放硬件、Function/APP_* 放用户运行函数”的工程分层约定。
- 复杂度：中
- 状态：已实施
- 最后更新：2026-08-19

## 一、当前理解

课件明确了 4 个物理按键及其输入逻辑：KEY1～KEY3 使用 GPIOB 的 PB0/PB1/PB2，KEY4（WK_UP）使用 GPIOA 的 PA0；按键空闲为高电平、按下为低电平，因此底层 GPIO 采用内部上拉。课件中的 `key_read_raw()` 返回 0 表示无按键、1～4 表示按键编号，并强调该读取不包含消抖。

本次只补齐可供后续简单按键逻辑或 ebtn 使用的硬件层，不实现 `key_process_simple()`、消抖、单击/双击/长按、事件回调、组合键和调度任务。

## 二、复杂度判定（G1）

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 是 | 计划新增 `../HardWare/KEY/KEY.c`、`../HardWare/KEY/KEY.h`，并更新 `../HeaderFiles/HeaderFiles.h`、`../Function/Function.c`、`.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx`，共 6 个文件。 |
| H2 改数据库结构 | 否 | 本次仅实现 GD32 GPIO 输入驱动，不涉及数据库。 |
| H3 新增/改对外接口 | 否 | 新增的是嵌入式 C 硬件函数，不是 HTTP/API 接口。 |
| H4 涉及权限/鉴权 | 否 | 不涉及权限、认证或用户身份。 |
| H5 涉及资金/订单/库存 | 否 | 不涉及业务数据。 |
| H6 改公共模块 | 是 | `HeaderFiles.h` 是工程聚合头文件，Key 驱动头文件将作为公共硬件入口被后续按键逻辑复用。 |
| H7 引入新依赖 | 否 | 只复用工程已有 GD32F4xx 标准外设库，不增加第三方依赖。 |
| H8 跨端协同 | 否 | 只修改单片机 C 工程。 |
| H9 改构建/部署/CI | 是 | 新增源文件需要登记到 `.eide/eide.yml` 和 Keil `Epiphany_GD32_CIMC.uvprojx`，并补充 Key 头文件搜索路径。 |
| H10 业务口径不明 | 否 | 课件已明确端口、引脚、按下有效电平和原始读取返回值；实际板卡仍需上板核对。 |

- 命中条数：3（H1、H6、H9）
- 判定结果：中等，进入 G2 设计确认。
- 用户确认降级：否。

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|--------|------|------|
| 课件按键映射 | KEY1=PB0、KEY2=PB1、KEY3=PB2、KEY4/WK_UP=PA0；按下为低电平 | `D:/desktop/2027年CIMC培训/HTML课件/嵌入式开发08：Key与Easy_Button库/index.html` 中 GPIO 输入说明和 `key_read_raw()` 代码块。 |
| 输入配置 | 课件推荐按键使用上拉，空闲高、按下接地 | 同上课件中的 Pull-up 说明。 |
| 原始读取接口 | `key_read_raw()` 返回 0～4，且不做消抖 | 同上课件 `key_read_raw()` 代码块及警告说明。 |
| 现有 Key 驱动 | 已新增 `HardWare/KEY/KEY.c`、`KEY.h`；`Function/APP_KEY.c/.h` 仍作为用户层占位文件存在 | 硬件初始化、原始编号读取和按 ID 读取已实现，用户层占位文件保持不改。 |
| 现有 GPIO 约定 | 工程使用 GD32 标准外设库 `rcu_periph_clock_enable()`、`gpio_mode_set()`、`gpio_input_bit_get()` | `../HardWare/LED/LED.c` 与 `../Library/GD32F4xx_standard_peripheral/Include/gd32f4xx_gpio.h`。 |
| 构建登记 | `.eide/eide.yml` 和 Keil 工程均已登记 `HardWare/KEY/KEY.c` 及 Key 头文件路径；用户层占位文件仍按现有工程配置保留 | `.eide/eide.yml` 的 HardWare/Function 节点、`cppPreprocessAttrs.incList`，以及 `Epiphany_GD32_CIMC.uvprojx` 的 HardWare 组和 IncludePath。 |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口 | 本次处理 |
|----------|--------------------|----------|----------|
| GPIO 硬件驱动组织方式 | 是 | `../HardWare/LED/LED.c`、`../HardWare/LED/LED.h` | 沿用“独立硬件目录 + 初始化函数 + 头文件宏/接口”的结构，并使用大写 `../HardWare/KEY/` 目录。 |
| GD32 GPIO/RCU API | 是 | `../Library/GD32F4xx_standard_peripheral/Include/gd32f4xx_gpio.h`、`gd32f4xx_rcu.h` | 直接复用，不新增依赖。 |
| Key 硬件能力 | 否 | 当前能力地图无 Key 记录，工程也无 Key 文件 | 新增 Key 底层，并在 G3 通过后登记到能力地图。 |
| SysTick/调度器 | 是 | `../User/systick.c`、`../Function/Function.c` | 本次不复用其时间处理；Key 底层不承担周期扫描。 |

## 五、设计方案

### 5.1 推荐方案

1. 新增 `../HardWare/KEY/KEY.h`，定义 4 个按键 ID、端口/引脚映射、按键数量，以及 `Key_Init()`、`key_read_raw()`、`key_is_pressed()` 三个硬件层接口。
2. 新增 `../HardWare/KEY/KEY.c`：分别打开 GPIOA/GPIOB 时钟，将 PA0、PB0～PB2 配置为数字输入+内部上拉；按低电平判定按下。
3. `key_read_raw()` 按课件映射返回 0～4；`key_is_pressed(key_id)` 按指定 ID 返回 1（按下）或 0（释放），便于后续 ebtn 的 `get_state_fn` 直接调用。未知 ID 返回 0。
4. 将 Key 硬件源文件加入 `.eide/eide.yml` 和 Keil 工程，将 `HardWare/KEY` 头文件目录加入两套构建配置，并在 `HeaderFiles.h` 暴露公共入口；在系统初始化函数中只增加一次 `Key_Init()`，不增加按键任务。
5. 后续用户运行逻辑只放在 `../Function/APP_KEY.c/.h`；本次不向该文件写入按键处理逻辑，`Function.c` 仅保留系统初始化和调度框架职责。
6. 对同时按下的情况保持课件 `key_read_raw()` 的顺序语义：若多个键同时有效，后检查的有效键覆盖前一个结果，KEY4 优先级最高；后续若需要多键并行，再由上层使用 `key_is_pressed()` 或另行设计位图接口。

### 5.2 不采用的方案

| 方案 | 不采用原因 |
|------|------------|
| 在底层加入 10～20 ms 扫描、消抖和事件状态机 | 课件将这些职责放在 `key_process_simple()`/ebtn 层；本次需求明确只要硬件底层。 |
| 直接把 KEY1～KEY4 状态做成位图返回 | 课件 `key_read_raw()` 的公开示例返回按键编号 1～4；为保持课件接口一致，本次不改变其返回语义。 |
| 在 Key 驱动中控制 LED 或修改调度任务 | 会把硬件读取和应用行为耦合，超出本次范围。 |
| 使用 EXTI 中断处理按键 | 课件给出的底层是 GPIO 轮询读取，且本次不实现事件层；引入中断会扩大设计和验收范围。 |

### 5.3 复用与新增边界

- 复用：现有 GD32 标准外设库、LED 驱动的硬件目录组织方式、`HeaderFiles.h` 聚合入口和 `System_Init()` 初始化边界。
- 新增：4 个按键的 GPIO 上拉初始化、原始编号读取和按 ID 读取接口。
- 明确不做：不实现消抖、按键事件、ebtn 集成、组合键、调度任务、LED 响应和文档页面修改。

## 六、影响范围

| 范围 | 是否影响 | 说明 |
|------|----------|------|
| Key 硬件代码 | 是 | 新增 `HardWare/KEY/KEY.c`、`KEY.h`。 |
| Key 用户运行代码 | 否 | `Function/APP_KEY.c/.h` 作为后续用户逻辑入口，本次不实现。 |
| 工程初始化 | 是 | `System_Init()` 增加一次 `Key_Init()`。 |
| 构建配置 | 是 | 登记 Key 源文件并补充头文件搜索路径。 |
| LED、SysTick、调度算法 | 否 | 不修改已有行为。 |
| ebtn/按键事件逻辑 | 否 | 仅提供后续可调用的硬件接口。 |
| HTML/Markdown 课件 | 否 | 本次以 HTML 为规格来源，不反向改课件内容。 |

## 七、风险与回滚

| 风险 | 影响 | 缓解措施 |
|------|------|----------|
| 课件引脚与实际板卡不一致 | 按键读取不到或读取错误 | 本次严格按课件实现；烧录前核对原理图，烧录后逐键验证。 |
| 实物按键不是低电平有效 | 按下/释放逻辑反转 | 当前按课件采用内部上拉+低电平有效；如实物相反，只调整底层有效电平判断。 |
| 多键同时按下 | `key_read_raw()` 只返回一个编号 | 明确保持课件顺序语义；多键需求使用 `key_is_pressed()`，不在本次扩大接口。 |
| 没有调用 `Key_Init()` | GPIO 未配置，读取结果不可靠 | 在 `System_Init()` 统一调用一次，并通过构建和静态检查确认调用存在。 |

- 回滚：删除新增 `HardWare/KEY` 文件，撤销 `HeaderFiles.h`、`Function.c`、`.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx` 中的 Key 相关改动；不改 LED、SysTick 和调度主体。

## 八、验收标准（G3 计划）

| 验收项 | 验证方式 | 期望结果 |
|--------|----------|----------|
| 映射验收 | 静态检查 Key.c/Key.h | KEY1～3 为 PB0/PB1/PB2，KEY4 为 PA0；输入为内部上拉；低电平判定按下。 |
| 接口验收 | 检查 `Key_Init()`、`key_read_raw()`、`key_is_pressed()` 的声明、定义和调用 | 声明与定义一致，未知 ID 安全返回未按下。 |
| 构建验收 | 执行 Keil 工程构建 | 0 Error，0 Warning；Key.c 参与编译并完成链接。 |
| 符号验收 | 检查构建 map/listing | 能看到 Key 初始化和原始读取符号。 |
| 硬件验收 | 上板逐个按下 KEY1～KEY4 | 读取结果分别为 1、2、3、4；未按下返回 0。 |

## 九、实现结论

- [x] 已完成 G1 复杂度判定。
- [x] 已完成能力地图核对。
- [x] 已形成推荐实现方案和验收标准。
- [x] 用户已确认进入实现。
- [x] 已完成 Key 硬件底层实现和工程构建登记。

## 十、实现完成与 G3 验收

- 实现文件：`../HardWare/KEY/KEY.c`、`../HardWare/KEY/KEY.h`。
- 初始化接入：`../Function/Function.c` 的 `System_Init()` 调用 `Key_Init()`；未向 `../Function/APP_KEY.c/.h` 写入用户业务逻辑。
- 工程接入：`.eide/eide.yml` 和 `Epiphany_GD32_CIMC.uvprojx` 已登记 Key 源文件及 `HardWare/KEY` 头文件搜索路径。
- 静态验收：KEY1～3 为 PB0/PB1/PB2，KEY4 为 PA0；全部为内部上拉，低电平判定按下。
- 构建验收：Keil 增量构建成功；`compiler.log` 显示 `Program Size: Code=1100 RO-data=460 RW-data=12 ZI-data=1028`，map 中可见 `key.o(i.Key_Init)` 被 `System_Init` 引用。
- 未完成项：尚未进行实物上板逐键验证；需烧录后确认 KEY1～KEY4 实际返回 1～4。

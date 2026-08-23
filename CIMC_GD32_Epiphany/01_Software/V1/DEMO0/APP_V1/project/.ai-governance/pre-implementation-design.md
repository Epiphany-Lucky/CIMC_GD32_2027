# SysTick 1 ms 内部时钟计数（实现前设计）

> 本文档是 G2 门禁产物。状态为“待确认”时禁止写实现代码。

## 文档定位

- 类型：实现前设计
- 来源需求：在 `systick.c` 中获取 1 ms 的内部时钟计数，并同步更新 `D:/desktop/2027年CIMC培训/HTML+Markdown` 内容。
- 关联任务：无
- 复杂度：中
- 状态：已实施
- 最后更新：2026-08-19

## 一、当前理解

工程已经把 SysTick 配置为 1 kHz 中断，并由 `SysTick_Handler()` 调用 `delay_decrement()`。本次需要在现有时基模块中增加一个从 0 开始、每个 SysTick 中断累加 1 的 32 位毫秒计数器，同时提供只读函数供主循环按时间戳调度任务；阻塞式 `delay_1ms()` 保持兼容。课程 02 的 Markdown 和 HTML 已经讲解 `sys_ms/get_system_ms()`，本次将其从“教学重写片段”同步为当前工程的实际接口。

## 二、复杂度判定

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 否 | 当前计划修改 4 个文件：`../User/systick.c`、`../User/systick.h`、`D:/desktop/2027年CIMC培训/HTML+Markdown/02_SysTick与系统时基/Markdown/02_SysTick与系统时基.md`、`D:/desktop/2027年CIMC培训/HTML+Markdown/02_SysTick与系统时基/HTML/index.html`。 |
| H2 改数据库结构 | 否 | 搜索范围为项目源代码与配置：`rg -n -S "CREATE TABLE|ALTER TABLE|数据库|database" .. -g '*.c' -g '*.h' -g '*.yml'`，0 命中；本次也不涉及数据库。 |
| H3 新增/改对外接口 | 否 | 本次新增的是嵌入式 C 模块内的 `get_system_ms()` 读取函数，不是 HTTP endpoint、请求/响应结构或状态码。 |
| H4 涉及权限/鉴权 | 否 | 本次文件清单中没有角色、登录态或鉴权校验；搜索 `rg -n -S "权限|鉴权|认证|role|token|login" .. -g '*.c' -g '*.h'`，0 命中。 |
| H5 涉及资金/订单/库存 | 否 | 本次只处理 SysTick 时间计数，不涉及金额、扣减、对账、支付状态或库存。 |
| H6 改公共模块 | 是 | `../User/systick.h:16` 通过 `../HeaderFiles/HeaderFiles.h` 对公共头文件暴露；`../User/main.c:1`、`../Function/Function.c:2`、`../HardWare/LED/LED.h:13` 通过公共头文件进入工程，`../User/gd32f4xx_it.c:36` 直接使用该模块；当前接口已有 `../Function/Function.c:8`、`../User/gd32f4xx_it.c:138` 两处调用。 |
| H7 引入新依赖 | 否 | `.eide/eide.yml` 的依赖列表为空，本次只使用现有 `stdint.h` 和 SysTick 能力，不增加第三方库。 |
| H8 跨端协同 | 否 | 改动范围是单片机 C 工程与配套课程文档，不涉及前后端或多服务契约。 |
| H9 改构建/部署/CI | 否 | `.eide/eide.yml`、Keil 工程和上传配置不在本次修改范围。 |
| H10 业务口径不明 | 否 | 课程文档已明确 `sys_ms` 是系统绝对时间、由中断更新并由 `get_system_ms()` 读取：`D:/desktop/2027年CIMC培训/HTML+Markdown/02_SysTick与系统时基/Markdown/02_SysTick与系统时基.md:18`、`:104-109`。 |

- 命中条数：1（H6）
- 判定结果：中等
- 是否存在用户确认降级：否
- 降级后跳过的治理项：无
- 降级后剩余风险：无

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|--------|------|------|
| 相关页面 | 不涉及 | 本次是裸机 C 工程与课程文件同步，不涉及 Web 页面功能逻辑。 |
| 相关接口 | 工程已有 `systick_config()`、`delay_1ms()`、`delay_decrement()`；计划增加 `get_system_ms()` | `../User/systick.h:40-45`；`../User/systick.c:46-83`。 |
| 相关数据库 | 不涉及 | 搜索词 `CREATE TABLE|ALTER TABLE|数据库|database`，范围 `APP_V1` 下 `*.c/*.h/*.yml`，0 命中。 |
| 相关权限 | 不涉及 | 搜索词 `权限|鉴权|认证|role|token|login`，范围 `APP_V1` 下 `*.c/*.h`，0 命中。 |
| 相关文档 | 课程 02 的 Markdown 与 HTML 已有 `sys_ms/get_system_ms()` 教学内容，但路径和“教学重写”表述仍指向旧示例 | Markdown:18、37-38、61-96；HTML:index.html:22、49-80。 |
| 相关已有实现 | 1 kHz SysTick 已存在；中断已经调用 `delay_decrement()`，适合在该函数中同步增加毫秒计数 | `../User/systick.c:46-55`；`../User/gd32f4xx_it.c:136-139`。 |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口（具体路径） | 本次处理 | 若新增，为何不能复用 |
|----------|--------------------|---------------------|----------|---------------------|
| 前端组件 / 页面模式 | 否 | 无；本次不涉及前端 | 不涉及 | |
| 共享状态 / hooks / 工具函数 | 是 | `../User/systick.c`、`../User/systick.h` | 扩展 | |
| 后端 Service / Mapper | 否 | 无；本次不涉及后端 | 不涉及 | |
| 权限 / 审计 / 异常 / 日志 | 否 | 无；本次不涉及权限、审计或日志 | 不涉及 | |
| 数据库脚本 / 测试数据 | 否 | 无；本次不涉及数据库 | 不涉及 | |
| 文档模板 / 流程文档 | 是 | `D:/desktop/2027年CIMC培训/HTML+Markdown/02_SysTick与系统时基/Markdown/02_SysTick与系统时基.md`、`.../HTML/index.html` | 复用并同步 | |

## 五、设计方案

### 5.1 推荐方案

在 `../User/systick.c` 中新增 `volatile static uint32_t sys_ms = 0U`，复用现有 `delay_decrement()` 作为每 1 ms 的统一维护入口，在其中执行 `sys_ms++`；在 `../User/systick.h` 中声明 `uint32_t get_system_ms(void)`，在 `systick.c` 中返回该计数值。保留 `SysTick_Config(SystemCoreClock / 1000U)`、`delay_1ms()` 和现有中断链路不变。同步更新课程 02 的 Markdown/HTML：使用当前项目路径、当前真实代码、getter 用法和 32 位回绕说明。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 在 `gd32f4xx_it.c` 中直接新增全局计数器 | 把 `sys_ms++` 写入 `SysTick_Handler()` | 会把时基状态分散到中断文件，削弱 `systick.c` 作为时基模块的封装；现有 Handler 已经复用 `delay_decrement()`，在统一维护入口扩展更小。 |
| 用空循环或 `delay_1ms()` 推导系统时间 | 通过阻塞等待估算当前时间 | 受主频、优化级别和执行路径影响，不能提供全局单调毫秒时间，也会阻塞主循环。 |

### 5.3 复用与新增边界

- 本次复用：现有 `SysTick_Config(SystemCoreClock / 1000U)`、`SysTick_Handler()` → `delay_decrement()` 调用链，以及 `delay_1ms()` 的兼容行为。
- 本次扩展：`systick.c/h` 增加累计毫秒状态和只读 getter；课程 02 的两种文档格式改为反映真实实现。
- 本次新增：`sys_ms` 私有计数状态、`get_system_ms()` 公共读取入口。
- **明确不做：** 不改系统时钟初始化、不改中断优先级、不改已有延时 API、不把复杂业务放进 SysTick、不改构建/下载配置、不更新其他课程页面。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| 前端页面 | 否 | 无前端页面功能改动。 |
| 后端接口 | 否 | 无后端接口。 |
| 数据库 | 否 | 无数据库。 |
| 权限 | 否 | 无权限逻辑。 |
| 脚本 / 配置 | 否 | 不改 `.eide/eide.yml`、Keil 工程或上传配置。 |
| 项目文档 | 是 | 同步 `02_SysTick与系统时基/Markdown/02_SysTick与系统时基.md` 与 `.../HTML/index.html`。 |
| API 文档 | 否 | `get_system_ms()` 是工程头文件 API，课程代码块会同步说明；不单独生成 API 文档。 |
| 流程文档 | 否 | 不改培训流程或课程总览。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| SysTick 实际频率不是 1 kHz | `SystemCoreClock` 未在配置前反映真实内核频率 | `sys_ms` 的单位与真实时间偏离 | 保留现有 `SysTick_Config(SystemCoreClock / 1000U)`，并在验收中检查配置链路；运行频率仍需上板或示波器验证。 |
| 计数器 32 位回绕 | 运行约 49.7 天后 `sys_ms` 从最大值回到 0 | 直接比较绝对值的任务可能误判 | 文档要求使用 `(uint32_t)(now_ms - last_run) >= interval_ms`，不使用绝对值大小比较。 |
| 中断未接入现有 Handler | 启动向量或 `SysTick_Handler()` 被其他实现覆盖 | 计数器不递增 | 不改现有 Handler 入口，并通过源码搜索与构建符号检查确认调用链。 |

- **回滚方案：** 恢复本次四个修改文件到实现前版本，移除 `sys_ms`、`get_system_ms()` 及课程 02 中对应的真实工程说明；不触碰现有构建配置和其他课程目录。

## 八、验收标准

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| 功能验收 | `rg -n "sys_ms|get_system_ms|delay_decrement" ../User/systick.c ../User/systick.h ../User/gd32f4xx_it.c`；`UV4.exe -b Epiphany_GD32_CIMC.uvprojx -j0` | 计数器定义、递增、getter 声明/实现和中断调用链齐全；Keil 构建日志为 `0 Error(s), 0 Warning(s)` | `systick.c:38-39、79-96` 与 `systick.h:45-47` 命中；构建成功 | ✅ |
| 数据验收 | 静态检查 `sys_ms` 类型、初始化值和递增位置；检查链接映射 | `volatile static uint32_t sys_ms = 0U`，每次 `delay_decrement()` 递增 1，链接映射保留 `sys_ms` 数据项 | `Listings/Epiphany_GD32_CIMC.map` 命中 `sys_ms ... Data 4 systick.o(.data)` | ✅ |
| 权限验收 | 不适用 | 本次无权限逻辑 | 不适用 | ✅ |
| 文档验收 | 对 Markdown/HTML 搜索旧路径 `081501/APP/User`，并检查 `sys_ms/get_system_ms()` 代码片段 | 旧路径 0 命中；两种文档都与当前接口一致 | 旧路径搜索 0 命中；Markdown/HTML 均包含当前路径、递增逻辑、getter 和回绕说明 | ✅ |

## 九、实现前结论

- [x] 可以进入实现，且已完成验收。
- [ ] 需要先补充调查。
- [ ] 需要用户确认业务口径。
- [ ] 需要拆分成多个任务。
- [ ] 用户已确认降级为轻量流程，并已记录跳过项和剩余风险。

## 十、实现完成

- 推荐方案：在现有 `systick.c` 的 `delay_decrement()` 中累加 `volatile static uint32_t sys_ms`，通过 `get_system_ms()` 提供读取；同步更新课程 02 的 Markdown/HTML。
- 复用：现有 1 kHz SysTick 配置、Handler 调用链、`delay_1ms()` 和课程 02 文档结构。
- 新增（含理由）：`sys_ms` 私有计数状态与 `get_system_ms()` 读取入口；当前代码没有累计毫秒计数，而课程文档已经使用该接口，因此需要在现有时基模块内补齐。
- 明确不做：不改时钟初始化、中断优先级、构建配置、已有延时接口、其他课程内容和复杂业务逻辑。
- 主要风险：系统时钟未正确初始化会影响 1 ms 精度；32 位计数器需按无符号差值处理回绕；上板运行效果需硬件验证。
- 待确认口径：无；按现有课程定义将计数器命名为 `sys_ms`，单位为自 SysTick 启动以来的毫秒数。
- 用户确认：2026-08-19，用户原话：“进入实现”。

已确认进入实现并完成 G3 验收。

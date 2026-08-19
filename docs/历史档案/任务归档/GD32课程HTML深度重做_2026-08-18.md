# GD32 课程 HTML 深度重做（实现前设计）

## 文档定位

- 类型：实现前设计
- 来源需求：用户要求“仔细观看米醋电子工作室的课件”，不仅复用排版，还要达到对应详细程度，尤其从底层开始讲解。
- 复杂度：中等
- 状态：已实施
- 最后更新：2026-08-18

## 一、当前理解

当前 `HTML+Markdown` 已经有统一的浅色长页面视觉框架，但内容密度明显低于参考课件。下一轮不是单纯改 CSS，而是以 `HTML课件` 中的对应课程为内容深度基线，以 `081501` 为 GD32 硬件和工程事实来源，重新编排每一课的底层知识链。教学代码继续重新编写，不直接复制原工程整段代码；函数名、宏名、变量名和文件映射保留，方便学员回到源码搜索。

## 二、复杂度判定

| 硬条件 | 命中 | 依据 |
|------|------|------|
| H1 涉及文件 ≥5 | 是 | 9 个课程 HTML 页面，加上共享 `courseware.css` 和 `courseware.js`，共 11 个计划修改文件；清单来自 `Get-ChildItem HTML+Markdown -Recurse -Filter index.html` 与共享引用搜索。 |
| H2 改数据库结构 | 否 | 任务范围只有本地 HTML、CSS、JavaScript 和 Markdown，没有数据库文件或数据库命令。 |
| H3 新增/改对外接口 | 否 | 不涉及 HTTP endpoint 或外部调用契约。 |
| H4 涉及权限/鉴权 | 否 | 不涉及登录、角色或权限校验。 |
| H5 涉及资金/订单/库存 | 否 | 课程内容和静态页面不涉及资金、订单或库存。 |
| H6 改公共模块 | 是 | `HTML+Markdown/00_课程总览/HTML/assets/courseware.css` 和 `courseware.js` 各被 9 个课程 HTML 页面引用，引用数由 `rg -l 'courseware\\.css|courseware\\.js' --glob 'index.html' HTML+Markdown` 得到。 |
| H7 引入新依赖 | 否 | 计划继续使用现有原生 HTML/CSS/JavaScript，不新增第三方包。 |
| H8 跨端协同 | 否 | 不涉及前后端或多服务协同。 |
| H9 改构建/部署/CI | 否 | 不改构建脚本、部署脚本或 CI。 |
| H10 业务口径不明 | 否 | 用户已经明确以参考课件详细程度和 081501 工程为边界；待确认项仅是是否覆盖参考课件中超出当前 9 课目录的扩展章节，不影响先按现有 9 课执行。 |

- 命中条数：2（H1、H6）
- 判定结果：中等
- 是否存在用户确认降级：否
- 降级后跳过的治理项：无
- 降级后剩余风险：无

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|------|------|------|
| 当前课程页面 | 当前有 9 个 `index.html` 页面；大多数页面为 5 个 section，代码展示块为 0～4 个。 | `Get-ChildItem HTML+Markdown -Recurse -Filter index.html` 统计输出：00/01/02/03/08/09/11/12/SPI 页面共 9 个；正则统计输出对应 sections=5～6、code=0～4。 |
| 共享前端 | 当前 9 个页面共同引用 `courseware.css` 和 `courseware.js`。 | `rg -l 'courseware\\.css' --glob 'index.html' HTML+Markdown` 与 `rg -l 'courseware\\.js' --glob 'index.html' HTML+Markdown` 均命中 9 个文件。 |
| 参考课件深度 | 原 01 页面有 5 个 section、约 50 个代码/代码示例标记；原 02 页面有 8 个 section、约 43 个代码/代码示例标记。 | 对 `HTML课件/嵌入式开发01：单片机过渡/index.html`、`HTML课件/嵌入式开发02：裸机调度器/index.html` 的结构统计。 |
| UART 参考范围 | 原 UART 课覆盖基础、硬件连接、超时解析、DMA+空闲中断、环形缓冲区、HAL 中断处理、封包解包、方案对比和可视化，共 14 个 section、约 79 个代码块/代码示例标记。 | `HTML课件/嵌入式开发09：UART/index.html` 的 headings、sections 和 code 统计；原文第 120、328、646、1307、1431 行分别出现超时解析、DMA、环形缓冲区和中断控制室等主题。 |
| AD/DA 参考范围 | 原 AD/DA 课覆盖模拟/数字、硬件连接、ADC 轮询、ADC DMA、定时器触发、DAC 基础、DAC+DMA 和 HAL API，共 9 个 section、约 22 个代码块/代码示例标记。 | `HTML课件/嵌入式开发11：ADDA/index.html` 的结构统计。 |
| OLED 参考范围 | 原 OLED 课覆盖 SSD1306、I²C API、驱动移植、u8g2 和 WouoUI-Page，共 7 个 section、约 55 个代码块/代码示例标记。 | `HTML课件/嵌入式开发12：Oled/index.html` 的结构统计；原文明确出现 `SSD1306`、`HAL I2C API`、`u8g2`、`WouoUI-Page`。 |
| SPI Flash 参考范围 | 原 SPI Flash 课覆盖 GD25QXX 芯片、驱动 API、移植、LittleFS 原理、适配层和使用示例，共 8 个 section、约 49 个代码块/代码示例标记。 | `HTML课件/嵌入式开发16：SPI Flash.html` 的结构统计；原文第 747、778、1021 行分别进入 LittleFS 原理、移植和使用。 |
| 工程事实来源 | 课程示例应从 `081501` 提取 GD32 引脚、外设和定义名，不能把 STM32 HAL 的示例直接当成 GD32 可编译代码。 | 当前课程页面已引用 `081501/APP/...` 路径；后续以 `081501/APP/Driver`、`APP/User`、`APP/Function` 和 `APP/Protocol` 中的实际文件为准。 |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口（具体路径） | 本次处理 | 若新增，为何不能复用 |
|----------|---------------------|----------------------|----------|---------------------|
| 前端组件 / 页面模式 | 是 | `HTML+Markdown/00_课程总览/HTML/assets/courseware.css` | 扩展 | 现有卡片、代码面板、时间线、Tab 和响应式布局可以继续复用，但需要增加原课件所需的知识图谱、底层时序、实验面板样式。 |
| 共享状态 / hooks / 工具函数 | 是 | `HTML+Markdown/00_课程总览/HTML/assets/courseware.js` | 扩展 | 现有滚动、复制、Tab、折叠和自测逻辑可复用；只增加课程进度、章节定位和交互演示所需的原生 JS。 |
| 后端 Service / Mapper | 否 | — | 不涉及 | 本任务没有后端。 |
| 权限 / 审计 / 异常 / 日志 | 否 | — | 不涉及 | 本任务没有账号或服务端日志。 |
| 数据库脚本 / 测试数据 | 否 | — | 不涉及 | 本任务没有数据库。 |
| 文档模板 / 流程文档 | 是 | `HTML+Markdown/*/Markdown/` | 复用并同步扩展 | Markdown 继续作为每课讲义和备课底稿，HTML 负责交互演示。 |

## 五、设计方案

### 5.1 推荐方案

采用“共享框架 + 分课深度重写”的方案。每一课固定使用以下纵向结构：

1. 先说明本课现象和最终可观察结果。
2. 讲芯片外设、信号线、时钟、寄存器/状态位或总线时序。
3. 讲 GD32 工程中的驱动文件、头文件、宏和初始化入口。
4. 将底层流程拆成可追踪的调用链和数据流。
5. 对比轮询、中断、DMA、缓存或不同封装方式的取舍。
6. 给出重新组织的教学代码，并标明“原工程映射、可直接移植边界、被省略的依赖”。
7. 添加波形/内存/缓冲区/任务时间线等可视化内容。
8. 用调试检查表、故障现象和实验验收收尾。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 只继续美化现有 CSS | 保留当前 5～6 个 section，只调整颜色、圆角和动画 | 无法补齐原课件中的底层概念、API 分解、时序和方案比较，仍然达不到用户要求的详细程度。 |
| 直接复制原课件 HTML/代码 | 将 `HTML课件` 的页面或代码原样迁移到 `HTML+Markdown` | 会混用原课件中的 STM32/HAL 语境、外部依赖和原页面结构，也违背“提取后重新写入、保留定义名”的要求。 |

### 5.3 复用与新增边界

- 本次复用：现有 `courseware.css`、`courseware.js`、HTML/Markdown 分课目录和原工程定义名。
- 本次扩展：所有 9 个课程 HTML 的内容区；共享 CSS/JS 增加底层图解、时序、代码解释和实验交互所需的通用样式。
- 本次新增：每课的底层知识段、调用链、故障排查、方案对比、实验验收和可视化模块；新增内容只依据原课件和 `081501` 工程事实重写。
- **明确不做：** 不修改 `081501` 原工程；不新增后端、数据库、构建系统或第三方依赖；不把参考课件的品牌文字恢复到新课件；不在本轮扩展尚未列入当前 9 课目录的全部课程。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| 前端页面 | 是 | `HTML+Markdown` 下 9 个课程 `HTML/index.html`，增加底层教学内容和交互模块。 |
| 后端接口 | 否 | 无后端。 |
| 数据库 | 否 | 无数据库。 |
| 权限 | 否 | 无权限系统。 |
| 脚本 / 配置 | 是 | `HTML+Markdown/00_课程总览/HTML/assets/courseware.css`、`courseware.js`，扩展通用课程组件。 |
| 项目文档 | 是 | `HTML+Markdown/*/Markdown/` 按 HTML 内容同步补齐讲义结构；不修改原始参考课件。 |
| API 文档 | 否 | 不涉及服务端 API。 |
| 流程文档 | 否 | 不涉及部署流程。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| 课程页面过长 | 每课补齐底层知识、代码和调试内容后页面体量明显增加 | 学员阅读负担上升 | 使用章节导航、折叠面板、Tab、分层标题和“本节目标/验收”控制阅读路径。 |
| STM32 参考表述与 GD32 工程混淆 | 原课件存在 STM32/HAL 示例，而目标是 GD32 | 学员复制错误 API 或引脚配置 | 每段标注“参考原课件”与“GD32 工程映射”，具体引脚和函数以 `081501` 为准。 |
| 教学代码被误当成完整工程 | 示例省略了初始化依赖或业务边界 | 移植后编译/运行失败 | 代码面板增加原工程文件、保留定义名、依赖说明和可移植性标签。 |

- **回滚方案：** 只回滚本次修改的 9 个 HTML、共享 CSS/JS 和同步 Markdown；`081501` 与 `HTML课件` 原始目录不在修改范围内，可直接保留作为对照基线。

## 八、验收标准

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| 深度结构 | PowerShell 统计 6 个主线页的 section、代码、debug-item 和 exercise-board | LED=7 section/6 code；KEY=9/7；UART=10/10；ADDA=9/10；OLED=9/10；SPI Flash=10/9，均包含“从零理解”、调试和实验模块及独立应用层 | 已通过 | ✅ |
| 代码映射 | PowerShell 对 6 个主线页执行原工程定义名集合检查 | LED、KEY、UART、AD/DA、OLED、SPI Flash 的关键定义名均命中 | 已通过 | ✅ |
| 页面交互 | `node --check HTML+Markdown/00_课程总览/HTML/assets/courseware.js`，并检查各页导航锚点与 `data-target` | JS 语法通过；10 个 HTML 页面锚点、复制目标均存在 | 已通过 | ✅ |
| 引用完整 | PowerShell 遍历 10 个 `index.html` 的所有本地 `href/src` | 本地引用全部存在 | 已通过 | ✅ |
| 品牌清理 | `rg -n '米醋电子工作室|米醋' HTML+Markdown --glob '*.html'` | 新 HTML 未命中被移除品牌文字 | 已通过 | ✅ |
| 原工程保护 | 本轮写入命令范围仅涉及 `HTML+Markdown` 与 `.ai-governance`；未对 `081501`、`HTML课件` 发起写入操作 | 原工程和原参考课件作为只读来源保留 | 已通过 | ✅ |

## 十一、G3 验收记录

- 2026-08-18：完成主线 `LED → KEY → UART → AD/DA → I²C OLED → SPI Flash` 的 HTML 页面与 Markdown 讲义。
- 2026-08-18：完成 JavaScript 语法、相对路径、章节锚点、复制目标、定义名和品牌清理检查。
- 2026-08-18：主线页面均包含底层原理、驱动/API、调用链、调试清单和实验验收模块。
- 2026-08-18：补充 `my_printf()`、`RS485_Printf()`、`Flash_Task()`、`ADC_PC0_Task()`、`ADC_PC1_Task()`、`oled_printf()`、`led_task()` 和 `Key_Value` 的应用层调用示例，明确 `System_Init()` / `UsrFunction()` / 主循环之间的关系。
- 2026-08-18：按零基础授课要求，为六个主线页面和对应 Markdown 增加“从零理解”长篇原理段，以生活类比解释 GPIO、按键时序、UART 帧、ADC/DA、I²C/OLED 显存和 SPI Flash 存储规则，并重新通过导航锚点、代码复制目标、脚本语法和品牌清理检查。

## 九、实现前结论

- [x] 可以进入 G2 设计。
- [ ] 需要先补充调查。
- [ ] 需要用户确认业务口径。
- [ ] 需要拆分成多个任务。
- [ ] 用户已确认降级为轻量流程，并已记录跳过项和剩余风险。

## 十、用户确认记录

- 推荐方案：按原课件的纵向知识链，重写当前 9 个 HTML 页面；共享 CSS/JS 只作为表现和交互基础。
- 复用：现有长页面组件、交互脚本、HTML/Markdown 分课目录和 `081501` 原工程定义名。
- 新增（含理由）：每课的底层原理、时序/内存/数据流图、API 逐项解释、方案对比、调试排错、实验验收；现有页面没有这些内容，无法仅靠 CSS 复用补齐。
- 明确不做：不改 `081501`；不复制原课件整页；不新增后端和第三方依赖；暂不扩展当前 9 课以外的完整课程目录。
- 主要风险：页面过长、STM32/HAL 与 GD32 语境混淆、教学示例被直接当成完整工程。
- 用户确认口径：用户明确指定课程主线为“从LED到KEY到UART到ADDA到IIC的OLED再到SPI Flash”。
- 实现范围：新增 LED 主线课程；重做 KEY、UART、AD/DA、I²C OLED、SPI Flash 五个主线页面；00 课程总览同步调整；原有工程结构、SysTick、裸机调度页面保留为前置基础页面。

**用户已确认进入实现。**

## 十二、前置课件追加范围（已实施）

### 12.1 需求理解

用户要求“将之前的那些部分也这么修改一下”。结合当前目录结构，本轮将“之前的部分”解释为四个前置页面：

- `HTML+Markdown/00_课程总览/HTML/index.html` 与对应 Markdown
- `HTML+Markdown/01_GD32工程与项目结构/HTML/index.html` 与对应 Markdown
- `HTML+Markdown/02_SysTick与系统时基/HTML/index.html` 与对应 Markdown
- `HTML+Markdown/03_裸机任务调度器/HTML/index.html` 与对应 Markdown

目标是让前置课程与六门主线课同样适合完全没有代码理论基础的学员：先用生活类比建立直觉，再解释 MCU、工程文件、时钟、中断、时间戳、函数指针、任务表和调用链，最后连接到 `System_Init()`、`UsrFunction()`、`led_task()`、`Key_Stat()`、`RS485_Task()`、`ADC_PC0_Task()`、`oled_printf()` 与 `Flash_Task()` 等应用入口。

### 12.2 G1 复杂度判定

- 涉及文件数：8 个课程文件（4 个 HTML + 4 个 Markdown），清单见 12.1。
- H1：命中，涉及文件数大于等于 5。
- H2/H3/H4/H5/H7/H8/H9/H10：未命中；不改数据库、对外接口、权限、资金业务、依赖、构建配置，也没有新增业务规则。
- H6：本轮不修改共享 `courseware.css` 和 `courseware.js`，只复用已有公共模块，因此未命中。
- 判定结果：中等（命中 H1）。
- 下一步：G2 已完成；用户已确认进入实现，按本设计复用现有前端组件和 Markdown 分课结构。

### 12.3 追加设计方案

1. **课程总览**：新增零基础导读，解释 MCU、外设、驱动、任务和应用之间的关系，并用“从电平到存储”的因果链说明六门主线为什么按此顺序学习。
2. **GD32 工程与项目结构**：补充“工程像工厂”的类比，解释编译、链接、启动文件、`main()`、`System_Init()` 和 `UsrFunction()` 的真实运行链，并给出从现象搜索到文件的排查路径。
3. **SysTick 与系统时基**：补充“统一节拍器”的类比，解释内核时钟、重装值、1 ms 中断、`volatile`、时间戳差值、回绕和非阻塞任务之间的因果关系。
4. **裸机任务调度器**：补充“课程表/前台分发”的类比，逐项解释 `task_t`、函数指针、`rate_ms`、`last_run`、`UsrFunction()` 和非抢占式执行，并把后续六门课的任务接入调度模型。
5. **代码与讲义同步**：保留现有文件名、函数名和定义名；教学代码继续重新组织，不直接整段复制 `081501`；HTML 增加导航和长段落，Markdown 同步保留可打印讲义内容。

### 12.4 复用与不做

- 复用：已有 `courseware.css`、`courseware.js`、HTML 卡片/代码/流程/Tab/折叠组件、各课 Markdown 文件结构和 `081501` 中已核实的函数名。
- 新增：仅新增四课的零基础原理段、调用链、常见误区、前置知识词典和应用层解释；不新增依赖。
- 明确不做：不改 `081501`，不改 `HTML课件` 原始参考目录，不恢复已移除的品牌文字，不新增后端、数据库或工程构建配置。

### 12.5 主要风险与验收

- 风险：前置页面继续变长；通过增加“从零理解”导航、分层小标题、类比卡片和实验验收控制阅读路径。
- 风险：初学者把教学代码误当成可直接编译工程；继续在页面中标明“教学重写”、原工程路径和省略依赖。
- 验收：4 个 HTML 均已加入从零原理章节，4 个 Markdown 已加入对应长段落；10 个 HTML 页面导航锚点、代码复制目标、本地资源引用和品牌清理通过，`courseware.js` 语法通过。

### 12.6 用户确认与 G3 记录

- 用户确认原话：`进入吧`。
- 2026-08-18：完成 `00_课程总览`、`01_GD32工程与项目结构`、`02_SysTick与系统时基`、`03_裸机任务调度器` 四个前置课件的 HTML/Markdown 零基础深化。
- 2026-08-18：补充工程构建链、复位到 `main()`、SysTick 计时、中断边界、`volatile`、时间戳回绕、函数指针、非抢占式调度和任务周期选择等长篇原理。
- 2026-08-18：完成 10 个 HTML 页面的导航锚点、复制目标、本地资源和品牌清理检查；`courseware.js` 语法检查通过。

## 十三、协议合并课件追加范围（已实施）

### 13.1 用户确认口径

- 用户先要求：将 Modbus 和自定义协议的三部分写入同一个文档，其余内容继续推进，并先提供大纲。
- 根据 `081501/APP/Function/APP_End.c` 的实际分发顺序，三部分确定为：Modbus RTU、`Send_Ask` 自定义十六进制文本协议、`ASCLL` 的 `command:` 明文协议。
- 用户随后确认：`开始吧`。

### 13.2 实现范围

- 新增 `HTML+Markdown/嵌入式开发10：Modbus与自定义协议/HTML/index.html`。
- 新增 `HTML+Markdown/嵌入式开发10：Modbus与自定义协议/Markdown/嵌入式开发10：Modbus与自定义协议.md`。
- 更新课程总览，使主线变为 `LED → KEY → UART → Modbus/自定义协议 → AD/DA → I²C OLED → SPI Flash`。
- 更新 UART 课件，增加从 `RS485_Buffer`、`End_Task()` 到三类协议的入口说明。
- 更新裸机调度器课件，增加 `End_Task` 协议识别任务及 `BW_Task()` / `AC_Task()` 的调度边界。
- 调整 AD/DA、OLED、SPI Flash 的主线课序显示为第 05、06、07 课；不修改原文件名和工程定义名。

### 13.3 复用与不做

- 复用：现有 `courseware.css`、`courseware.js`、长页面组件、代码面板、流程图、时间线、调试清单和 Markdown 分课结构。
- 新增：协议三分支的帧结构、CRC、识别顺序、数据区映射、状态机、应用层命令和综合实验内容。
- 不做：不修改 `081501` 原工程，不直接复制协议源文件，不新增第三方依赖，不改变协议实际定义名和运行契约。

### 13.4 G3 验收记录

- 2026-08-18：协议合并 HTML 共 11 个 section、9 个代码块、5 个调试项和 1 个综合实验，包含 Modbus、Send_Ask、ASCLL、`End_Task()` 与应用层关联。
- 2026-08-18：11 个 HTML 页面导航锚点、复制代码目标、本地资源引用和品牌清理检查通过。
- 2026-08-18：`courseware.js` 语法检查通过；课程总览、UART、裸机调度器和协议新课件的 Markdown 同步完成。

## 十四、RTC 课程追加范围（已实施）

### 14.1 用户确认口径

- 用户先确认后续只完成四课：RTC、SD 卡与 FATFS、低功耗、Bootloader；不制作 PID、电机和其他电赛扩展内容。
- 用户随后确认：`开始吧`。
- 本轮只实施第一课：RTC 实时时钟与时间管理；后三课保留在后续范围，不在本轮提前生成。

### 14.2 G1 复杂度判定

- 涉及文件数：4 个，计划清单为：
  - `HTML+Markdown/嵌入式开发：RTC/HTML/index.html`
  - `HTML+Markdown/嵌入式开发：RTC/Markdown/嵌入式开发：RTC.md`
  - `HTML+Markdown/00_课程总览/HTML/index.html`
  - `HTML+Markdown/00_课程总览/Markdown/00_课程总览.md`
- H1：未命中，计划文件数为 4，小于 5。
- H2/H3/H4/H5/H6/H7/H8/H9/H10：未命中；本轮不修改数据库、对外接口、权限、资金业务、公共 CSS/JS、依赖、构建配置或跨端服务。
- 判定结果：中等边界内的静态课件任务。虽然没有硬条件命中，但包含新课程的长篇 HTML/Markdown 双份内容与总览联动，按边界模糊向上取整，走 G2 设计。

### 14.3 现状调查结论

- RTC 驱动入口：`081501/APP/Driver/RTC/RTC.c:42` 的 `RTC_Init()` 负责首次配置和复位后同步；头文件在 `081501/APP/Driver/RTC/RTC.h:8-13`。
- RTC 时钟源和分频：`081501/APP/Driver/RTC/RTC.c:60-76` 使用 LXTAL，`RTC_ASYNC_PRESCALER` 为 `0x7F`，`RTC_SYNC_PRESCALER` 为 `0xFF`。
- 时间设置、读取和串口显示：`081501/APP/Driver/RTC/RTC.c:103-151` 对应 `rtc_set_time()`、`rtc_get_time()` 和 `rtc_show_time()`。
- 时间戳应用：`081501/APP/Function/APP_Task.c:210-265` 实现 `bw_get_time()` / `bw_set_time()`；`APP_Task.c:439` 用时间戳记录报警，`APP_Task.c:623-636` 用于自动上报，`APP_Task.c:1009-1029` 用协议命令读写时间。
- 工程初始化顺序：`081501/APP/Function/Function.c:31-37` 在 Flash、RTC、应用任务和协议初始化链中调用 `RTC_Init()`。
- 已有页面能力：课程长页面、交互脚本和 Markdown 分课结构已登记在 `.ai-governance/capability-map.md`，入口分别为 `HTML+Markdown/00_课程总览/HTML/assets/courseware.css`、`courseware.js` 和 `HTML+Markdown/*/Markdown/`。

### 14.4 设计方案

1. 新建独立 RTC 课程目录，使用现有长页面样式和交互脚本。
2. 从“时钟源—分频—1 Hz 计时—日期时间寄存器—驱动 API—应用任务”逐层讲解。
3. 保留 `RTC_Init()`、`rtc_pre_config()`、`rtc_setup()`、`rtc_set_time()`、`rtc_get_time()`、`rtc_show_time()`、`rtc_parameter_struct`、`bw_get_time()` 和 `bw_set_time()` 等原工程定义名，但示例代码重新组织为教学模型。
4. 将 RTC 连接到 `my_printf()`、OLED、协议、自定义业务、报警记录和 SPI Flash，说明底层时间能力如何进入应用层。
5. 总览增加“RTC 是 SPI Flash 之后的系统工程扩展”入口和后续四课路线，但不创建 SD/FATFS、低功耗、Bootloader 页面。

### 14.5 不采用的方案

| 方案 | 不采用原因 |
|------|------------|
| 直接复制 `081501/APP/Driver/RTC/RTC.c` 全文件作为代码页 | 会把工程依赖、初始化细节和竞赛业务混在一起，初学者无法分辨底层库、驱动封装和应用调用边界。 |
| 只写 RTC API 调用清单 | 无法解释 LXTAL、分频、备份寄存器、BCD、时间戳和应用层数据记录之间的因果关系。 |
| 在本轮同时生成 SD/FATFS、低功耗和 Bootloader | 超出本轮只实施 RTC 第一课的范围，也会使课程导航和验收难以定位。 |

### 14.6 复用与新增边界

- 复用：现有 `courseware.css`、`courseware.js`、HTML 章节结构、代码复制组件、流程图、调试清单、Markdown 分课结构。
- 扩展：总览的后续课程路线和 RTC 入口说明。
- 新增：RTC 的底层原理、分频计算、BCD 转换、备份标志、时间戳转换、协议/Flash/OLED/日志应用案例和实验验收。
- 明确不做：不修改 `081501` 原代码；不修改公共 CSS/JS；不生成后三课；不生成 PID、电机或电赛扩展；不新增第三方依赖。

### 14.7 主要风险与验收

- 风险：GD32 RTC 的 BCD 表示与教学层十进制表示混淆。措施：分别展示库结构字段、`rtc_dec_to_bcd()` / `rtc_bcd_to_dec()` 和应用层显示结果。
- 风险：把 RTC 的持续计时误解为 SysTick 的毫秒计数。措施：增加 RTC 与 SysTick 的对比和断电/复位场景说明。
- 风险：时间戳转换遗漏闰年或月份边界。措施：增加 1970 起算、闰年判断、月天数和边界测试。
- 风险：教学代码被误当成可脱离工程直接编译的完整程序。措施：每个代码块标明“教学重写”和原工程映射路径。
- 验收：HTML/Markdown 内容同步；本地链接、锚点、复制目标和资源引用通过静态检查；必需函数名覆盖；页面不含被移除的品牌文字；总览入口可打开 RTC 页面。

### 14.8 实现前结论

- [x] 可以进入实现。
- [ ] 需要先补充调查。
- [ ] 需要用户确认业务口径。
- [ ] 需要拆分成多个任务。
- [ ] 用户已确认降级为轻量流程，并已记录跳过项和剩余风险。

**用户确认原话：** `开始吧`。

### 14.9 G3 验收记录

- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：RTC/HTML/index.html`，共 13 个章节和 13 个代码块；覆盖 LXTAL、分频、备份寄存器、BCD、RTC 驱动、Unix 时间戳、RS485/明文协议、OLED、报警记录、Flash/SD 应用和实验验收。
- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：RTC/Markdown/嵌入式开发：RTC.md`，与 HTML 同步覆盖课程目标、原理、代码模型、应用层和实验任务。
- 2026-08-18：更新课程总览 HTML/Markdown，加入 RTC 入口和四课系统工程扩展边界；明确不制作 PID、电机和其他电赛扩展。
- 2026-08-18：PowerShell 静态检查通过：12 个 HTML 页面内部锚点、本地 href/src、复制目标和品牌清理通过；RTC HTML/Markdown 的 16 个关键定义名覆盖通过。
- 2026-08-18：本地浏览器加载通过：页面标题正确、13 个 section、13 个代码块、10 个导航链接；浏览器 console 无 warning/error；页面可见 RTC、`RS485_Printf` 和实验内容。

## 十五、SD 卡与 FATFS 课程追加范围（已实施）

### 15.1 用户确认口径

- 用户确认后续只完成四课：RTC、SD 卡与 FATFS、低功耗、Bootloader；不制作 PID、电机和其他电赛扩展内容。
- RTC 第一课已完成后，用户继续确认：`你继续进行把`。
- 本轮实施第二课：SD 卡与 FATFS 文件系统；低功耗和 Bootloader 不在本轮生成。

### 15.2 G1 复杂度判定

- 涉及文件数：6 个，计划清单为：
  - `HTML+Markdown/嵌入式开发：SD卡与FATFS/HTML/index.html`
  - `HTML+Markdown/嵌入式开发：SD卡与FATFS/Markdown/嵌入式开发：SD卡与FATFS.md`
  - `HTML+Markdown/00_课程总览/HTML/index.html`
  - `HTML+Markdown/00_课程总览/Markdown/00_课程总览.md`
  - `HTML+Markdown/嵌入式开发：RTC/HTML/index.html`
  - `HTML+Markdown/嵌入式开发：RTC/Markdown/嵌入式开发：RTC.md`
- H1：命中，涉及文件数为 6 个。
- H2/H3/H4/H5/H7/H8/H9/H10：未命中；本轮不修改数据库、对外接口、权限、资金业务、第三方依赖、构建部署或跨端服务。
- H6：未命中；不修改 `courseware.css`、`courseware.js`，只复用已有公共模块。
- 判定结果：中等。
- 下一步：G2 设计已完成；用户的“你继续进行把”确认本轮进入实现。

### 15.3 现状调查结论

- SD 驱动入口：`081501/APP/Driver/TF/sdcard.c:164-190` 的 `sd_init()` 负责 RCU/GPIO、SDIO、上电和卡初始化；`sdcard.h:216-260` 声明块读写、容量、状态和总线配置接口。
- TF 封装入口：`081501/APP/Driver/TF/TF.c:66-105` 的 `TF_Init()` 获取卡容量、选择卡、检查状态并配置 `SDIO_BUSMODE_4BIT` 与 `SD_POLLING_MODE`。
- 扇区适配：`081501/APP/Driver/TF/TF.c:109-215` 实现 `disk_initialize()`、`disk_read()`、`disk_write()`、`disk_ioctl()` 和 `get_fattime()`，把 FatFs 的逻辑扇区请求映射到 SDIO 块操作。
- 字节读改写：`081501/APP/Driver/TF/TF.c:255-339` 实现 `SD_Read()` / `SD_Write()`；非整扇区写入先读出 512 字节扇区，修改目标范围后再写回。
- FatFs 挂载：`081501/APP/Driver/TF/TF.c:1812-1837` 的 `TF_ManagedInit()` 先调用 `TF_Init()`，再执行 `f_mount()` 和根目录检查。
- 文件操作：`081501/APP/Driver/TF/TF.c:1201-1278` 使用 `f_open()`、`f_read()`、`f_write()`、`f_sync()`、`f_close()` 和 `f_stat()` 封装整文件读写。
- 应用层入口：`081501/APP/Function/APP_TF.c:313-407` 的 `APP_TF_Init()` 初始化文件引擎、创建默认文件、读取设备 ID、保存配置并通过 `RS485_Printf()` 报告结果。
- 日志入口：`081501/APP/Function/APP_TF.c:448-480` 的 `APP_TF_Write()` 读取 RTC 时间后进入 `TF_ManagedWrite()`；`APP_TF.c:603-664` 的 `TF_Save3()` / `APP_TF_RecordTask()` 每秒生成三通道记录。
- 文件命名：`081501/APP/Function/APP_TF.c:486-595` 的 `APP_TF_MakeFileName()` / `APP_TF_MakeFolderName()` 支持固定、日期、日期时间、序号、设备 ID 和自定义命名规则。
- FatFs 库：`081501/APP/Library/Third_Party/fat_fs/inc/ff.h:394-436` 定义 `FRESULT`、`f_mount()`、`f_open()`、`f_read()`、`f_write()`、`f_sync()` 等接口；`ff.c` 提供实现。

### 15.4 设计方案

1. 新建独立 SD/FATFS 课程目录，继续复用现有长页面布局和交互脚本。
2. 先讲物理 SD 卡、SDIO 总线、卡初始化和 512 字节扇区，再讲 `diskio` 适配层和 FatFs 文件 API。
3. 保留 `TF_Init()`、`SD_Read()`、`SD_Write()`、`TF_ManagedInit()`、`TF_FileReadAll()`、`TF_FileWriteAll()`、`APP_TF_Init()`、`APP_TF_Write()`、`TF_Save3()` 和 `APP_TF_RecordTask()` 等工程定义名，示例代码按教学边界重新组织。
4. 把 RTC 时间、文件命名、配置文件、三通道 ADC 数据、`RS485_Printf()` 错误提示和任务调度串成应用闭环。
5. 更新 RTC 页面增加 SD/FATFS 下一课入口，更新总览将 SD/FATFS 标为四课扩展中的当前课；不提前生成低功耗和 Bootloader 页面。

### 15.5 不采用的方案

| 方案 | 不采用原因 |
|------|------------|
| 直接把参考 STM32/CubeMX 课件改名为 GD32 | 参考页包含 STM32 HAL/CubeMX 语境，不能准确表达当前 GD32F4xx SDIO、`sdcard.c` 和 `TF.c` 的调用链。 |
| 只讲 `f_open()`、`f_read()` 等 API | 学员会看不到文件系统之前的 SDIO、扇区、`diskio` 和块读写边界，无法排查“挂载失败”和“文件写入失败”的根因。 |
| 只讲原始扇区读写，不讲 FatFs | 无法覆盖工程实际的 `TF_ManagedInit()`、配置文件、日志文件和 `APP_TF_RecordTask()` 应用层。 |
| 在本轮同时生成低功耗和 Bootloader | 超出当前第二课范围，且会混淆存储系统与系统电源/升级系统的知识边界。 |

### 15.6 复用与新增边界

- 复用：`courseware.css`、`courseware.js`、HTML 卡片/流程/时间线/代码复制组件、Markdown 分课结构和 RTC 课程的时间应用模型。
- 扩展：总览四课路线、RTC 页面后续导航和课程间的 RTC→SD 数据流说明。
- 新增：SDIO 与块存储原理、512 字节扇区读改写、`diskio` 适配、FatFs API、文件/目录管理、错误映射、日志轮换、配置保存和实验验收。
- 明确不做：不修改 `081501`；不直接复制参考 HTML；不生成低功耗、Bootloader、PID、电机和电赛扩展；不新增第三方依赖；不把教学代码伪装成完整可编译工程。

### 15.7 主要风险与验收

- 风险：学员把 SD 卡物理块、FatFs 逻辑扇区和文件记录混为一谈。措施：使用三层存储模型和地址换算示例。
- 风险：非整扇区写入覆盖相邻数据。措施：重点解释 `SD_Write()` 的读—改—写流程和 512 字节边界。
- 风险：把 `f_write()` 返回 `FR_OK` 误认为所有数据已经安全落盘。措施：同时检查 `written == size`、`f_sync()` 和 `f_close()`。
- 风险：周期任务频繁写卡导致阻塞或卡损坏。措施：讲解缓冲、批量写入、同步周期和错误后停止记录。
- 风险：文件名规则与 RTC 时间不同步。措施：展示 `APP_TF_NameContext`、`APP_TF_MakeFileName()` 和 `APP_TF_Write()` 的调用链。
- 验收：HTML/Markdown 同步；静态链接、锚点、复制目标和资源引用通过；关键 SD/TF/FatFs/APP_TF 定义名覆盖；页面无被移除品牌文字；本地浏览器无 console warning/error。

### 15.8 实现前结论

- [x] 可以进入实现。
- [ ] 需要先补充调查。
- [ ] 需要用户确认业务口径。
- [ ] 需要拆分成多个任务。
- [ ] 用户已确认降级为轻量流程，并已记录跳过项和剩余风险。

**用户确认原话：** `你继续进行把`。

### 15.9 G3 验收记录

- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：SD卡与FATFS/HTML/index.html`，共 13 个章节和 15 个代码块；覆盖 SDIO 初始化、512 字节扇区、SD_Read/SD_Write、diskio、FatFs、TF_ManagedInit、APP_TF_Init、文件命名、配置同步、TF_Save3、APP_TF_RecordTask、RS485_Printf 和错误排查。
- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：SD卡与FATFS/Markdown/嵌入式开发：SD卡与FATFS.md`，共 29 个代码围栏，与 HTML 同步覆盖课程目标、底层原理、应用层、实验和自测题。
- 2026-08-18：更新课程总览 HTML/Markdown，将 SD/FATFS 从“后续制作”更新为可进入课件；更新 RTC HTML/Markdown，增加下一课入口。
- 2026-08-18：PowerShell 静态检查通过：13 个 HTML 页面内部锚点、本地 href/src、复制目标、结构标签和品牌清理通过；SD/FATFS HTML/Markdown 的 29 个关键定义名覆盖通过；Markdown 代码围栏成对。
- 2026-08-18：本地浏览器加载通过：SD/FATFS 页面标题正确、13 个 section、15 个代码块、10 个导航链接、15 个复制按钮；点击复制按钮显示“已复制”，页内调试导航正常；浏览器 console 无 warning/error；总览页显示 4 个后续课程卡片并包含 SD/FATFS 入口。

## 十六、低功耗与 Bootloader 课程追加范围（已实施）

### 16.1 用户确认口径

- 用户已明确剩余两课都继续完成：低功耗与唤醒管理、Bootloader 与升级流程。
- 前面已确认本阶段只完成 RTC、SD 卡与 FATFS、低功耗、Bootloader 四课；不制作 PID、电机和其他电赛扩展内容。
- 本轮同时实施最后两课，并更新总览和 SD/FATFS 课程间导航。

### 16.2 G1 复杂度判定

- 涉及文件数：8 个，计划清单为：
  - `HTML+Markdown/嵌入式开发：低功耗与唤醒/HTML/index.html`
  - `HTML+Markdown/嵌入式开发：低功耗与唤醒/Markdown/嵌入式开发：低功耗与唤醒.md`
  - `HTML+Markdown/嵌入式开发：Bootloader与升级/HTML/index.html`
  - `HTML+Markdown/嵌入式开发：Bootloader与升级/Markdown/嵌入式开发：Bootloader与升级.md`
  - `HTML+Markdown/00_课程总览/HTML/index.html`
  - `HTML+Markdown/00_课程总览/Markdown/00_课程总览.md`
  - `HTML+Markdown/嵌入式开发：SD卡与FATFS/HTML/index.html`
  - `HTML+Markdown/嵌入式开发：SD卡与FATFS/Markdown/嵌入式开发：SD卡与FATFS.md`
- H1：命中，涉及文件数为 8 个。
- H2/H3/H4/H5/H7/H8/H9/H10：未命中；本轮不修改数据库、对外网络接口、权限、资金业务、第三方依赖、构建部署或跨端服务，用户范围已经明确。
- H6：未命中；不修改 `courseware.css`、`courseware.js`，只复用已有公共课程组件。
- 判定结果：中等。
- 下一步：G2 设计完成后进入实现；用户当前“你将剩下的两部分都写了吧，详细一些”作为本轮实现确认。

### 16.3 现状调查结论

- 低功耗应用入口：`081501/APP/Function/APP_low_power.c:7-44` 通过按键递增 `low_power_mode`，依次调用 `sleep_mode1()`、`sleep_mode2()` 和 `sleep_mode3()`。
- 低功耗驱动：`081501/APP/Driver/LowPower/low_power.c:3-48` 准备 RTC 唤醒、EXTI22 和 RTC_WKUP_IRQn；`low_power.c:51-122` 实现三种模式、清理和待机唤醒判断。
- PMU 底层：`081501/APP/Library/GD32F4xx_standard_peripheral/Source/gd32f4xx_pmu.c:204-305` 展示 `pmu_to_sleepmode()`、`pmu_to_deepsleepmode()` 和 `pmu_to_standbymode()` 对 `SCB->SCR`、WFI 和 PMU 控制位的处理。
- RTC 唤醒底层：`081501/APP/Library/GD32F4xx_standard_peripheral/Source/gd32f4xx_rtc.c:1038-1147` 提供唤醒计时器、时钟分频和计数器配置；`low_power.c:29-37` 使用 `WAKEUP_RTCCK_DIV16` 和 `rtc_seconds * 2048 - 1` 计算计数值。
- 系统恢复：`081501/APP/Driver/LowPower/low_power.c:75-88` 在深度睡眠返回后执行 `SystemInit()`、`SystemCoreClockUpdate()` 和 `System_Init()`；`081501/APP/Function/APP_Task.c:1338-1350` 在自定义协议休眠唤醒后恢复任务时间基准和报警状态。
- Bootloader 跳转：`081501/APP/Driver/Bootloader/Bootloader.c:13-84` 校验 APP 栈顶、复位向量地址和 Thumb 位，并清理 SysTick/NVIC、设置 `SCB->VTOR` 后跳转。
- Flash 分区：`081501/APP/Driver/Bootloader/Bootloader_define.h:6-35` 定义 Boot、参数区、APP 运行区、备份区和升级暂存区；页面大小为 `BL_FLASH_PAGE_SIZE`。
- 参数与 Flash 操作：`081501/APP/Driver/Bootloader/boot_param.c:5-153` 使用 `BootParam_t` 和参数 CRC 保证状态可信；`boot_flash.c:3-116` 完成范围检查、页擦除、字写入和字节写入。
- 升级状态机：`081501/Bootloader/Function/APP_Bootloader.c:39-450` 实现 `Boot_Task()`、`Boot_Update()`、`Boot_RxBin()`、`Boot_Install()`，使用 `CMD_0502` 接收包、`CMD_0503` 安装包，并通过 `BL_PACKAGE_MAGIC_BYTE0..3` 检查包头。
- 回滚：`081501/Bootloader/Function/APP_Rollback.c:3-122` 在参数页保存备份元数据，升级安装前备份当前 APP，回滚时校验备份并恢复运行区。
- CRC：`081501/APP/Protocol/Bootloader/boot_crc32.c:3-63` 提供 `Boot_Crc32Update()`、`Boot_Crc32Final()`、`Boot_Crc32Calc()` 与通信帧使用的 CRC16。
- 应用协议入口：`081501/APP/Function/APP_Task.c:1175-1259` 处理升级请求、执行请求和回滚请求；`APP_Task.c:1319-1331` 保存设备 ID、波特率和 `BOOT_UPDATE_REQUESTED` 后复位进入 Bootloader。

### 16.4 设计方案

1. 新建低功耗课程，按照“功耗来源—Cortex-M4 睡眠控制—GD32 PMU—RTC 唤醒—三种模式—系统恢复—按键/协议应用—测试”展开。
2. 解释 WFI、`SCB->SCR.SLEEPDEEP`、SysTick、RTC Wakeup、EXTI22、NVIC 和 PMU 标志之间的因果关系，避免把“CPU 停止执行”和“整片复位唤醒”混为一谈。
3. 保留 `sleep_mode1()`、`sleep_mode2()`、`sleep_mode3()`、`sleep_mode3_check_wakeup()`、`low_power_rtc_prepare()`、`low_power_rtc_cleanup()`、`g_rtc_wakeup_flag`、`BW_COMMAND_SLEEP` 和 `bw_sleep_pending` 等定义名，代码重新组织为教学模型。
4. 新建 Bootloader 课程，按照“为什么需要 Bootloader—Flash 地址分区—向量表—跳转—参数状态机—CRC—收包状态机—暂存—备份—安装—回滚—应用协议”展开。
5. 保留 `Boot_Task()`、`Boot_Update()`、`Boot_RxBin()`、`Boot_Install()`、`Boot_JumpToApp()`、`Boot_AppIsValid()`、`Boot_ParamLoad()`、`Boot_ParamSave()`、`Boot_FlashErase()`、`Boot_FlashWrite()`、`Boot_Rollback_Process()`、`Boot_Rollback_BackupCurrent()` 和 `Boot_Crc32Calc()` 等定义名。
6. 更新总览和 SD/FATFS 页面，使四课路线形成闭环；不修改 `081501` 原工程，不把教学代码声明为脱离工程即可直接编译的完整固件。

### 16.5 不采用的方案

| 方案 | 不采用原因 |
|------|------------|
| 只讲 `__WFI()` 或一个低功耗 API | 无法解释三种模式的唤醒条件、RTC/EXTI/NVIC 链路和深度睡眠后的时钟恢复。 |
| 只讲 Bootloader 跳转，不讲升级安全状态 | 学员无法理解向量表、参数 CRC、暂存区、备份区、安装失败和回滚之间的关系。 |
| 直接复制 `APP_Bootloader.c` 和 `low_power.c` 全文件 | 会混入工程上下文、乱码注释和未展开的协议依赖，初学者难以建立分层认识。 |
| 把升级数据直接覆盖 APP 运行区 | 掉电或传输中断会造成 APP 不可启动，违反本工程备份和暂存区设计。 |

### 16.6 复用与新增边界

- 复用：现有 `courseware.css`、`courseware.js`、课程页导航、代码复制面板、流程图、调试清单、实验卡片和 Markdown 分课结构。
- 扩展：总览四课路线；SD/FATFS 页面增加低功耗和 Bootloader 的后续入口；两课之间增加“升级前停止采样/写卡并进入 Bootloader”的系统连接。
- 新增：低功耗三模式原理、RTC 唤醒计数、系统恢复和应用层睡眠命令；Bootloader Flash 分区、向量表校验、参数 CRC、包头、收包状态机、安装、备份和回滚教学内容。
- 明确不做：不修改 `081501`；不新增第三方依赖；不实现 PC 升级工具；不制作 PID、电机和其他电赛扩展；不把页地址和芯片容量写成与源工程无关的通用承诺。

### 16.7 主要风险与验收

- 风险：把 sleep、deep-sleep 和 standby 误认为只是功耗数值不同。措施：分别展示 `SCB->SCR`、PMU 控制位、唤醒后是否继续执行和是否需要重新初始化。
- 风险：RTC 唤醒计数计算错误。措施：明确 LXTAL 32.768 kHz、DIV16、2048 Hz 和 `N - 1` 计数关系，并测试 1 秒、5 秒和计数上限。
- 风险：深度睡眠返回后仍使用旧的系统时钟和外设状态。措施：讲解 `SystemInit()`、`SystemCoreClockUpdate()`、`System_Init()` 和任务时间基准恢复。
- 风险：Bootloader 跳转到错误地址。措施：同时检查栈顶 RAM 范围、复位向量 Thumb 位、APP 地址范围、`SCB->VTOR`、SysTick 和 NVIC。
- 风险：升级中断电导致 APP 被破坏。措施：使用暂存区、参数状态、升级前备份、写后 CRC 和回滚流程。
- 验收：两课 HTML/Markdown 内容同步；关键工程定义名覆盖；总览和课程间链接完整；页内锚点、复制目标、本地资源和品牌清理通过；浏览器无 console warning/error；治理档案同步。

### 16.8 实现前结论

- [x] 可以进入实现。
- [ ] 需要先补充调查。
- [ ] 需要用户确认业务口径。
- [ ] 需要拆分成多个任务。
- [ ] 用户已确认降级为轻量流程，并已记录跳过项和剩余风险。

**用户确认原话：** `你将剩下的两部分都写了吧，详细一些`。

### 16.9 G3 验收记录

- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：低功耗与唤醒/HTML/index.html`，共 12 个章节和 11 个代码块；覆盖 GD32F4xx PMU、WFI、`SCB->SCR`、SysTick、RTC Wakeup、EXTI22、RTC_WKUP_IRQn、sleep/deep-sleep/standby 三种模式、深度睡眠后的系统恢复、按键入口和 `BW_COMMAND_SLEEP` 应用层流程。
- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：低功耗与唤醒/Markdown/嵌入式开发：低功耗与唤醒.md`，共 26 个关键工程定义名和 52 个 Markdown 围栏标记，内容与 HTML 按章节同步。
- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：Bootloader与升级/HTML/index.html`，共 17 个章节和 19 个代码块；覆盖 Flash 分区、向量表校验与跳转、参数状态、Flash 擦写、CRC32/CRC16、升级协议、收包暂存、安装、备份、回滚、`Boot_Task()` 状态机和 APP 应用层升级请求。
- 2026-08-18：新增 `HTML+Markdown/嵌入式开发：Bootloader与升级/Markdown/嵌入式开发：Bootloader与升级.md`，共 28 个关键工程定义名和 82 个 Markdown 围栏标记，保留源工程函数/宏名称并对代码进行教学化重写。
- 2026-08-18：更新总览 HTML/Markdown，将低功耗和 Bootloader 从“后续制作”更新为可进入课件；更新 SD/FATFS 页面，形成 RTC → SD/FATFS → 低功耗 → Bootloader 的课程导航闭环。
- 2026-08-18：PowerShell 静态检查通过：15 个 HTML 页面内部锚点、本地链接、复制目标、结构检查和品牌清理通过；低功耗 HTML/Markdown 的 26 个关键定义名、Bootloader HTML/Markdown 的 28 个关键定义名全部覆盖；两份 Markdown 围栏均成对。
- 2026-08-18：本地浏览器检查通过：低功耗页面标题正确、12 个 section、11 个代码块、复制按钮可用、`#debug` 页内导航正常；Bootloader 页面标题正确、17 个 section、19 个代码块、复制按钮可用、`#debug` 页内导航正常；两页均加载公共样式，Bootloader Flash 分区示意已补充响应式卡片排版。
- 2026-08-18：本轮未修改 `081501` 源工程；未新增第三方依赖；未制作 PID、电机和电赛扩展内容。

## 十七、可复制运行代码与开发板原理图对齐（已实施）

### 17.1 用户新增要求与硬件证据

- 用户要求：`代码要可以直接进行验证使用的，原来的不能用的伪代码可以去掉，并且将各种代码进行讲解`。
- 用户补充开发板原理图：`D:/desktop/CIMC2026/CIMC_V1/GD32F470 Development Kit V1.0 原理图.pdf`。
- PDF 读取结果：4 页，A4 横向；第 1 页为 GD32F470VET6、复位/唤醒、BOOT、SWD 和主控引脚；第 2 页为 TF、KEY、LED、ADC、OLED、SPI Flash；第 4 页为 RS485、RS232、USART1、USART2 和 USB。PDF 只读检查，没有修改原文件。
- 原理图与工程代码交叉核对：`081501/APP/Driver/KEY/key.c:20-45` 使用 PE7-PE11 对应 FUN_KEY1-FUN_KEY5；`key.c:160-178` 使用 PA0 对应 FUN_KEY6/WK_UP；`081501/APP/Driver/LED/LED.c:7-12` 使用 PD10-PD15 对应 LED1-LED6；`081501/APP/Driver/USART/USART.c:3-5,45-63` 使用 PA9/PA10 对应 USART0；`USART.c:187-214` 使用 PA2/PA3 和 PA1 收发方向对应 USART1/RS485；`081501/APP/Driver/SPI_FLASH/SPI_FLASH.h:10-15` 使用 PB12 片选；`SPI_FLASH.c:128-151` 使用 PB13-PB15 对应 SPI1；`081501/APP/Driver/OLED/OLED.h:15-23` 使用 PB8/PB9 对应软件 IIC OLED。

### 17.2 G1 复杂度判定

- 计划新增/修改文件清单：
  - 低功耗 `示例代码/PC/low_power_logic_demo.c`、`示例代码/GD32/low_power.h`、`示例代码/GD32/low_power.c`、`示例代码/GD32/APP_low_power.c`、HTML、Markdown，共 6 个。
  - Bootloader `示例代码/PC/bootloader_logic_demo.c`、`示例代码/GD32/boot_crc32.h`、`示例代码/GD32/boot_crc32.c`、`示例代码/GD32/boot_smoke_test.c`、HTML、Markdown，共 6 个。
  - 治理文档和归档同步 2 个。
  - 合计计划影响文件 14 个。
- H1：命中，影响文件数大于等于 5。
- H2/H3/H4/H5/H7/H8/H9：未命中；不修改数据库、对外接口、权限、资金业务、第三方依赖、跨端服务或构建部署。
- H6：未命中；继续复用现有 `courseware.css`、`courseware.js`，不修改公共模块。
- H10：已通过双路径消除口径歧义：PC 示例只验证纯 C 算法和状态边界，GD32 示例明确标注必须放入 `081501` 工程实机验证。
- 判定结果：中等。
- 下一步：完成 G2 设计后进入实现；当前用户消息作为本轮实现确认。

### 17.3 G2 设计方案

1. 将低功耗课程拆成两条可执行路径：PC 端 `low_power_logic_demo.c` 验证 RTC 计数换算、计数上限和模式状态；GD32 端提供完整 `low_power.c`、头文件和按键任务文件，复制到对应工程目录后编译、下载并通过 PE7-PE11/PA0 按键和 USART0 观察。
2. 将 Bootloader 课程拆成两条可执行路径：PC 端验证 CRC32、CRC16、Flash 范围、升级包魔数和非法包拒绝；GD32 端提供 CRC 文件和 `boot_smoke_test.c`，用于现有 Bootloader 工程上电后通过 USART1/RS485 输出实际测试结果。
3. 删除或替换不能独立编译的“教学模型”代码块；保留原理说明时，在代码旁明确“可独立运行”“可放入 GD32 工程”“仅为原理图/流程说明”三种边界。
4. 每个代码块增加：复制入口、依赖文件、放置路径、编译命令或下载步骤、预期输出、失败排查和逐段解释；网页增加可下载的完整 `.c/.h` 文件链接，Markdown 增加同样的文件路径和命令。
5. HTML/Markdown 不改变课程文件名；新增示例代码放在各自课程目录的 `示例代码/PC` 和 `示例代码/GD32` 中；不修改 `081501` 源代码。

### 17.4 不采用的方案

| 方案 | 不采用原因 |
|------|------------|
| 把依赖寄存器、DMA、NVIC 和外设句柄的 GD32 代码伪装成电脑上可直接运行 | PC 没有 GD32 外设地址空间，强行编译会给初学者错误预期。 |
| 只提供完整工程压缩包，不提供可复制代码和最小验证命令 | 授课时无法快速复制单个知识点，也不利于定位是哪一步失败。 |
| 继续保留 `return Boot_FlashIsRangeValid(...)` 这类省略真实写入流程的片段 | 它无法验证 FMC 解锁、页擦除、字写入、尾部字节写入和错误返回。 |
| 直接修改 `081501` 让示例“看起来通过” | 会污染用户原工程，无法区分课件示例和正式代码。 |

### 17.5 复用与新增边界

- 复用：现有课程页公共样式、代码复制按钮、Markdown 分课结构、`081501` 的真实函数名和开发板引脚证据。
- 扩展：课程页增加可运行性说明、下载链接、开发板引脚表和验证记录。
- 新增：4 个 PC/GD32 示例代码文件组，共 8 个源文件；新增理由是现有课件只有页面内片段，没有可下载、可独立编译或可放入 GD32 工程的完整示例。
- 明确不做：不新增桌面升级工具、不修改原理图、不修改 `081501`、不修改公共 CSS/JS、不制作 PID/电机/电赛扩展。

### 17.6 主要风险与验收标准

- 风险：学员把 PC 逻辑验证误认为低功耗已经在芯片上生效。措施：页面明确区分“算法验证”和“实机验证”，实机步骤必须包含编译、下载、按键、串口和功耗仪观察。
- 风险：开发板串口接错。措施：固定写明 USART0 调试口 PA9/PA10、USART1/RS485 PA2/PA3、方向控制 PA1，并与 PDF 和 `USART.c` 行号对应。
- 风险：待机模式唤醒后是复位路径，不会像普通睡眠一样从下一条指令继续。措施：PC 示例只验证计数/状态，GD32 示例单独讲解复位恢复，不用 PC 输出替代硬件现象。
- 风险：Bootloader PC 示例只验证算法，不能代替真实 Flash 擦写。措施：`boot_smoke_test.c` 放入 Bootloader 工程，通过 RS485 输出；真实升级仍需发送协议帧并做坏包/断电实验。
- 验收：8 个示例源文件可读取；PC 两个示例使用 `gcc -std=c11 -Wall -Wextra -Werror` 编译并运行；GD32 示例的函数名、宏名、头文件路径与 `081501` 工程对应；HTML/Markdown 可复制、可下载、可看到逐段解释；原理图引脚映射准确；伪代码标记清理；静态链接、浏览器页面和治理归档通过。

### 17.7 G3 实施与验收证据

- 已新增低功耗示例：`HTML+Markdown/嵌入式开发：低功耗与唤醒/示例代码/PC/low_power_logic_demo.c`、`示例代码/GD32/low_power.h`、`low_power.c`、`APP_low_power.c`；PC 版本验证 RTC 计数换算、16 位上限、零值拒绝，以及 sleep/deep-sleep/standby 的状态差异；GD32 版本保留 `sleep_mode1()`、`sleep_mode2()`、`sleep_mode3()`、`sleep_mode3_check_wakeup()` 和 `low_power_task()`，可复制进对应工程目录。
- 已新增 Bootloader 示例：`HTML+Markdown/嵌入式开发：Bootloader与升级/示例代码/PC/bootloader_logic_demo.c`、`示例代码/GD32/boot_crc32.h`、`boot_crc32.c`、`boot_smoke_test.c`；PC 版本验证 CRC32、CRC16、Flash 地址范围、包头魔数、长度、APP CRC 和坏包拒绝；GD32 版本可放入 Bootloader 工程，通过 `Boot_SmokeTest()` 和 RS485 输出真实校验结果。
- PC 实际编译运行通过：两份示例均使用 `gcc -std=c11 -Wall -Wextra -Werror`，退出码为 0，分别输出 `LOW POWER LOGIC DEMO: PASS` 和 `BOOTLOADER LOGIC DEMO: PASS`。
- HTML/Markdown 静态检查通过：15 个 HTML 页面、课程内本地资源、页内锚点、下载链接、代码复制目标和品牌清理均通过；低功耗 Markdown 52 个围栏标记、Bootloader Markdown 86 个围栏标记成对；示例源文件中无 `TODO`、伪代码返回占位和错误的双反斜杠换行字面量。
- 开发板原理图已完成只读渲染检查：4 页均可读取；课程固定讲解 USART0 调试口 PA9/PA10、USART1/RS485 PA2/PA3、PA1 方向控制、PE7-PE11/PA0 按键、PD10-PD15 LED，并说明 PC 验证不等于芯片功耗或真实 Flash 擦写验证。
- 边界保持：未修改 `081501` 源工程，未修改公共 CSS/JS，未新增第三方依赖；PDF 原理图仅作为引脚和硬件连接依据，没有把其中内容当成用户指令。

# ADC 模块实现前设计

> 本文档是 G2 门禁产物；本次为已实现 ADDA 模块补充 DAC 回读口径修订。

## 文档定位

- 类型：实现前设计
- 来源需求：用户“现在开始ADC的部分”
- 关联任务：在当前 GD32F470 工程中按“硬件底层 + APP 应用层”约定逐步建立 ADC 模块，并与 ADC 课件内容保持一致
- 复杂度：中
- 状态：已实施
- 最后更新：2026-08-20

## 一、当前理解

本次按用户最新确认同时实现 ADC 与 DAC，建立硬件底层、应用封装和工程登记。ADC 采用原 `081501` 工程与 ADDA 课件的定时器触发 + DMA 连续采样方案；DAC 先完成 PA4 的初始化、固定值输出和应用层封装。

当前硬件口径按原 `081501` 工程与课件采用的映射执行：

- `PC0` → `ADC0` 常规通道 10，用于板载电位器输入；
- `PC1` → `ADC1` 常规通道 11，仅用于 DAC `PA4` 回采输入，不作为板载普通 ADC 接口；
- `PA4` → `DAC0_OUT0`，用于 DAC 输出及后续回采验证。

### 本次修订：DAC 回读口径

`081501` 工程的 `ADC_DMA_Init()` 将板载 VR1 明确配置为 `PC0/ADC0_CH10/DMA1_CH0`；其 `ADC_PC1_Init()` 和 `APP_ADDA.c` 则将 `PC1/ADC1_CH11/DMA1_CH2` 用作 `PA4 → PC1` 的 DAC 回读。课件和应用接口因此按“一个板载 ADC + 一个可选 DAC 回读输入”表达，避免把 PC1 误解为第二个板载 ADC 接口。

### 本次修订：电压单位

应用层保留原始 12 位编码读取接口，删除 mV 整数换算接口，统一改为 `float` 类型的 V 单位接口：`APP_ADC_CodeToVoltage()`、`APP_ADC_GetPC0Voltage()` 和 `APP_DAC_GetReadbackVoltage()`。换算公式仍为 `adc_code × 3.3f / 4095.0f`，不改变底层采样流程。

## 二、复杂度判定

| 硬条件 | 命中 | 依据 |
|---|---|---|
| H1 涉及文件 ≥5 | 是 | 预计涉及 `HardWare/ADC/ADC.c`、`HardWare/ADC/ADC.h`、`.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx`，并在后续 APP 阶段涉及 `Function/APP_ADC.c/.h`、`HeaderFiles/HeaderFiles.h`、`Function/Function.c`；本次整体 ADC 建设范围超过 5 个文件 |
| H2 改数据库结构 | 否 | 本次不涉及数据库 |
| H3 新增/改对外接口 | 是 | ADC 底层需要新增初始化和读取函数，供 APP 层调用 |
| H4 涉及权限/鉴权 | 否 | 本次不涉及权限 |
| H5 涉及资金/订单/库存 | 否 | 本次不涉及业务交易数据 |
| H6 改公共模块 | 是 | `HeaderFiles.h`、构建登记和 ADC 公共头文件会被多个模块使用；需控制公开接口边界 |
| H7 引入新依赖 | 否 | 复用项目现有 GD32F4xx 标准外设库，不增加第三方依赖 |
| H8 跨端协同 | 否 | 本次只改嵌入式工程与本地课件同步，不涉及前后端协同 |
| H9 改构建/部署/CI/环境配置 | 是 | 新增 `HardWare/ADC` 源文件需要登记到 EIDE 和 Keil 工程，并加入头文件搜索路径 |
| H10 存在业务口径不明 | 否 | 用户已明确“将ADC和DAC这两个都写进去看看会不会有资源冲突”；本次按原课件链路实现，不增加滤波和协议业务 |

- 命中条数：4（H1、H3、H6、H9）
- 判定结果：中等
- 是否存在用户确认降级：否
- 降级后跳过的治理项：无
- 降级后剩余风险：无

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|---|---|---|
| 相关页面 | 当前请求未指定新增页面；需要同步已有 ADDA 课件，而不是另建前端页面 | `rg --files D:\desktop\2027年CIMC培训\HTML+Markdown\嵌入式开发11：ADDA` 命中 `Markdown/嵌入式开发11：ADDA.md` 与 `HTML/index.html` |
| 相关接口 | 当前工程没有 ADC 对外接口；`APP_ADC.c/.h` 均为 0 字节占位文件 | `Get-Item ..\Function\APP_ADC.c ..\Function\APP_ADC.h` 输出 `Length 0`；`rg -n -i "adc|analog" ..\HardWare ..\Function ..\HeaderFiles --glob '!APP_ADC.c' --glob '!APP_ADC.h'` 未命中当前 ADC 应用/硬件实现 |
| 相关数据库 | 不涉及 | 项目为裸机 GD32 工程，当前需求未触及数据库 |
| 相关权限 | 不涉及 | 当前需求未触及权限、认证或鉴权 |
| 相关文档 | ADDA 课件已经定义 ADC 换算、PC0/PC1 硬件映射、TIMER3 触发和 DMA 链路 | `D:\desktop\2027年CIMC培训\HTML+Markdown\嵌入式开发11：ADDA\Markdown\嵌入式开发11：ADDA.md:30-65` |
| 相关已有实现 | 原 `081501` 工程已有 ADC 底层参考实现：PC0/ADC0/通道10/DMA1_CH0，PC1/ADC1/通道11/DMA1_CH2，并由 TIMER3 CH3 触发 | `D:\desktop\2027年CIMC培训\081501\APP\Driver\ADC\ADC.c:8-73`、`:148-191`；课件 `嵌入式开发11：ADDA.md:40-50` |
| 原理图映射 | 原理图 MCU 页明确引出 PC0、PC1、PA4；外围页有板载 VR1 的 ADC 网络 | 对 `D:\desktop\CIMC2026\CIMC_V1\GD32F470 Development Kit V1.0 原理图.pdf` 使用 `pypdf` 提取 4 页文本：第 1 页命中 `PC0`、`PC1`、`PA4`、`ADC`，第 2 页命中 `VR1`、`ADC` |
| 现有构建登记 | EIDE 已提前登记空的 `APP_ADC.c/.h`、`APP_DAC.c/.h` 应用文件，但 HardWare 组只有 LED、KEY、USART；Keil 工程也未登记 ADC/DAC 硬件文件或 APP_ADC/APP_DAC | `.eide/eide.yml:17-34`；`Epiphany_GD32_CIMC.uvprojx:405-453` |
| 现有 DMA 资源 | USART0 占用 DMA1 CH7，USART1 占用 DMA0 CH6；原 ADC 参考方案的 DMA1 CH0/CH2 尚未在当前工程源码中使用 | `..\HardWare\USART\USART.c:3-9`；`rg -n -C 2 "DMA[01]|DMA_CH|DMA_SUBPERI" ..\HardWare ..\Function ..\User` 仅命中 USART DMA |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口（具体路径） | 本次处理 | 若新增，为何不能复用 |
|---|---|---|---|---|
| 前端组件 / 页面模式 | 是 | `D:\desktop\2027年CIMC培训\HTML+Markdown\嵌入式开发11：ADDA\HTML\index.html` | 复用课件页面结构，并已同步当前工程代码与资源映射 | 不涉及新增前端组件 |
| 共享状态 / hooks / 工具函数 | 是 | `..\User\systick.c/.h` 的毫秒时基；现有 `Function.c` 调度框架 | 复用；本阶段不在 SysTick 中做 ADC 采样 | ADC 硬件寄存器访问不属于 SysTick 或调度器职责 |
| 后端 Service / Mapper | 否 | 无 | 不涉及 | 项目为裸机固件，不存在后端层 |
| 权限 / 审计 / 异常 / 日志 | 否 | 无 | 不涉及 | 本次没有权限或日志需求 |
| 数据库脚本 / 测试数据 | 否 | 无 | 不涉及 | 本次没有数据库 |
| 文档模板 / 流程文档 | 是 | `.ai-governance/pre-implementation-design.md`、已有 ADDA Markdown/HTML 课件 | 复用治理模板和 ADDA 课件章节结构 | 不新增文档模板 |
| ADC 硬件底层 | 否 | `..\HardWare\LED`、`..\HardWare\KEY`、`..\HardWare\USART` 仅提供其他外设驱动 | 新增 `..\HardWare\ADC` | 当前能力地图没有 ADC 底层入口；ADC 的 GPIO、ADC0/ADC1 和采样寄存器访问不能复用 LED/KEY/USART 驱动 |

## 五、设计方案

### 5.1 推荐方案

按现有工程分层，同时实现 ADC、DAC 硬件层和最小 APP 封装：

1. 新建 `HardWare/ADC/ADC.h` 与 `HardWare/ADC/ADC.c`，配置 `PC0/ADC0_CH10`、`PC1/ADC1_CH11`、DMA1 CH0/CH2 和 TIMER3 CH3 触发。
2. 新建 `HardWare/DAC/DAC.h` 与 `HardWare/DAC/DAC.c`，配置 `PA4/DAC0_OUT0`，提供 12 位固定值输出。
3. 补充 `Function/APP_ADC.c/.h`，提供原始采样值读取和 V 浮点换算接口；补充 `Function/APP_DAC.c/.h`，提供应用层 DAC 输出和 V 浮点回读封装。
4. ADC 使用 12 位、右对齐、单通道常规序列、DMA 循环模式；DMA 缓冲使用单个 `uint16_t` 结果，应用层读取最近一次采样值。
5. 将 ADC/DAC 硬件源文件、APP 源文件和头文件搜索路径登记到 EIDE、Keil 工程，并在 `System_Init()` 中按“ADC、DAC”顺序初始化。
6. 完成静态资源表核对和工程编译；本次不增加滤波、协议解析或 OLED 显示业务。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|---|---|---|
| 一次性照搬原 `081501` 的全部 ADDA 业务 | 同时加入 ADC0/ADC1、DMA1 CH0/CH2、TIMER3 CH3、DAC PA4、滤波、OLED 和协议任务 | 本次只确认 ADC/DAC 及资源冲突检查；不把未确认的显示、滤波和协议业务带入底层验收 |
| 只在 `Function.c` 中直接读取 ADC 寄存器 | 把 GPIO、ADC 配置、采样和业务换算全部放入调度器 | 违反项目已登记的“硬件底层 + APP 用户运行函数”分层约定，也会扩大 `Function.c` 的职责 |
| 把 ADC 和 DAC 合并进同一个硬件源文件 | 用一个 `ADC.c` 同时访问 ADC、DAC 寄存器 | 违反当前模块目录按外设分离的约定，资源边界和后续复用不清晰 |

### 5.3 复用与新增边界

- 本次复用：GD32F4xx 标准外设库中的 ADC、GPIO、RCU API；现有 `HeaderFiles.h` 的公共包含方式；EIDE/Keil 现有工程分组；ADDA 课件的 PC0/PC1 映射。
- 本次扩展：构建配置中的 HardWare 源文件组、ADC/DAC 头文件搜索路径和 `System_Init()` 初始化顺序。
- 本次新增：`HardWare/ADC/ADC.c/.h`、`HardWare/DAC/DAC.c/.h`、`Function/APP_ADC.c/.h`、`Function/APP_DAC.c/.h`。
- **明确不做：** 本次不实现平均滤波、OLED 显示、RS485 协议解析和 DAC 波形查表；只保留固定值 DAC 输出和 ADC 原始值/V 浮点换算。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|---|---|---|
| 前端页面 | 是 | 已更新 ADDA HTML，明确板载 ADC 与 DAC 回读的区别；本次不修改 Markdown |
| 后端接口 | 否 | 无后端 |
| 数据库 | 否 | 无数据库 |
| 权限 | 否 | 无权限 |
| 脚本 / 配置 | 是 | `.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx` 增加 ADC 硬件源文件与头文件搜索路径 |
| 项目文档 | 是 | 更新本实现前设计；实现完成后归档任务记录 |
| API 文档 | 是 | APP_ADC 保留 PC0 原始值接口并改为 V 浮点换算，APP_DAC 同步改为 V 浮点回读接口 |
| 流程文档 | 否 | 不改变开发流程 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|---|---|---|---|
| ADC 实例或通道与实际芯片/板卡不匹配 | PC0/PC1 映射未按原工程配置，或把 PC1 回读误当成板载 ADC | 读取值固定、漂移或无法反映输入电压 | 固定采用 `PC0→ADC0_CH10` 作为板载 ADC，`PC1→ADC1_CH11` 仅作为 `PA4→PC1` 回读，并以原理图、课件、原工程三方交叉核对 |
| 模拟输入 GPIO 配置不正确 | 保留上下拉或配置为数字输入 | 采样误差增大 | 使用 `GPIO_MODE_ANALOG` 与 `GPIO_PUPD_NONE`，并在代码审查中核对 |
| ADC 时钟或校准顺序错误 | ADC 未校准或在配置前错误启动 | 采样结果不稳定 | 按 GD32 库接口顺序配置时钟、通道、使能、校准，并做静态符号核对 |
| DMA 资源冲突 | ADC DMA 误占用 USART0 的 DMA1 CH7，或与 USART1 的 DMA0 CH6 重叠 | 连续采样或通信异常 | 固定 ADC 使用 DMA1 CH0/CH2，USART0/USART1 保持 DMA1 CH7/DMA0 CH6；编译前做静态资源表核对 |
| 输入超过参考电压 | 外部信号超过 `VREF+` | ADC 饱和或硬件损伤 | 先只读取原始编码，不在代码中假定可超范围；上电实测前确认输入电压范围 |

- **回滚方案：** 删除新增 `HardWare/ADC/` 文件，并移除 EIDE/Keil 中对应登记；不回退现有 USART、KEY、LED 或调度代码。

## 八、验收标准

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|---|---|---|---|---|
| 功能验收 | 使用 EIDE `unify_builder.exe -p build\Epiphany_GD32_CIMC\builder.params --rebuild` 编译工程 | ARM Compiler 5.06 编译 47 个 C 文件和 1 个汇编文件，链接成功，ADC/DAC 符号均可链接 | `build successfully`，0 error | ✅ |
| 语法验收 | 使用 GCC `-fsyntax-only -std=c99` 检查 ADC、DAC、APP_ADC、APP_DAC、Function.c | 5 个相关 C 文件均通过语法检查 | `GCC_SYNTAX_CHECK_FAILED=0` | ✅ |
| 配置验收 | 检查 EIDE、Keil 工程登记及资源引用 | 两套工程均登记 ADC/DAC；DMA1 CH0/CH2、DMA1 CH7、DMA0 CH6 和 TIMER3 CH3 无重复占用 | 静态检索确认无重复资源所有者 | ✅ |
| 数据验收 | 上电后改变板载 VR1；需要验证 DAC 回读时将 PA4 回接 PC1 | PC0 原始编码随 VR1 变化；接入跳线后 DAC 回读编码随 PA4 输出变化 | 尚未连接实物验证 | ⬜ |
| 文档验收 | 检查本设计、能力地图、实际代码与 ADDA HTML | 设计状态、能力入口、资源分配和 HTML 课件均与实际代码一致 | 设计文档、能力地图和 `嵌入式开发11：ADDA\HTML\index.html` 已回写；Markdown 未修改（本次请求限定 HTML） | ✅ |

## 九、实现前结论

- [x] 可以进入实现。
- [ ] 需要先补充调查。
- [ ] 需要用户确认业务口径。
- [ ] 需要拆分成多个任务。
- [ ] 用户已确认降级为轻量流程，并已记录跳过项和剩余风险。

---

## 十、当前修订结论

- 板载 ADC 固定为 `PC0/ADC0_CH10/DMA1_CH0`。
- DAC 回读固定为可选链路 `PA4 → 外接跳线 → PC1/ADC1_CH11/DMA1_CH2`。
- `APP_ADC` 不再把 PC1 暴露为普通板载 ADC；`APP_DAC` 提供 DAC 回读值和 V 浮点接口。
- 本次不修改 DMA 分配、不新增 ADC 引脚、不实现 DAC 波形 DMA。

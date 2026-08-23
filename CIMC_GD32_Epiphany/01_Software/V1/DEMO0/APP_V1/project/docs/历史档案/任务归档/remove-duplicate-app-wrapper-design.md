# 全工程 APP 重复封装清理——实现前设计

> 本文档是 G2 实现前设计。当前状态：已实施。

## 文档定位

- 类型：实现前设计
- 来源需求：用户要求“不仅仅是 DAC 的部分，以前所有的代码都要改”，并明确工程中已经存在的代码不再重复编写；相关 HTML 课件同步修改。
- 复杂度：大
- 最后更新：2026-08-22

## 一、当前理解

本次不是删除所有 APP 层，而是全面检查当前工程中由此前任务增加的 APP 封装：如果 APP 函数只把参数原样转发给硬件函数，就删除该重复层，应用代码直接使用已有硬件接口；如果 APP 函数包含事件状态机、单位换算、边界检查、跨页处理、文本组织或用户任务，就保留它。受影响的课程 Markdown 和 HTML 要同步使用清理后的接口。

## 二、复杂度判定

| 硬条件 | 命中 | 依据 |
|----------|------|------|
| H1 涉及文件 ≥5 | 是 | 预计修改 `Function` 下 ADC/DAC/Flash/UART/RS485/OLED/Function 文件，公共头文件、两个工程登记文件、能力地图，以及 ADDA/UART/OLED/协议相关课程 Markdown/HTML，文件数超过 15。 |
| H2 改数据库结构 | 否 | 不涉及数据库。 |
| H3 新增/改对外接口 | 是 | 移除多个仅转发的 C 接口，并将调用点改为已有硬件接口。依据：`Function/APP_DAC.h:7-12`、`Function/APP_ADC.h:9-14`、`Function/APP_FLASH.h:6-14`、`Function/APP_UART.h:7-10`、`Function/APP_RS485.h:7-18`、`Function/APP_OLED.h:17-34`。 |
| H4 涉及权限/鉴权 | 否 | 当前范围没有权限、认证或鉴权代码。 |
| H5 涉及资金/订单/库存 | 否 | 当前范围没有交易数据。 |
| H6 修改公共模块 | 否 | 修改 `HeaderFiles.h` 仅移除重复头文件入口，不改变底层公共驱动行为。 |
| H7 引入新依赖 | 否 | 不增加任何第三方库或外部服务。 |
| H8 跨端协同 | 否 | 只涉及本地固件工程与课程文件。 |
| H9 修改构建/部署/CI/环境配置 | 是 | 需要同步修改 `.eide/eide.yml` 和 `Epiphany_GD32_CIMC.uvprojx` 的源文件登记。 |
| H10 存在业务口径不明 | 否 | 用户已明确要求清理重复代码；保留业务 APP、删除机械转发的边界可由静态实现判定。 |

- 命中条数：3（H1、H3、H9）
- 判定结果：大
- 是否存在用户确认降级：否
- 降级后跳过的治理项：无
- 降级后剩余风险：多个模块和多份课件同步修改时，接口残留或工程登记不一致会导致编译/授课内容不一致。

## 三、现状调查结论

### 3.1 APP 层逐模块判定

| 模块 | 当前 APP 内容 | 判定 | 依据 |
|------|---------------|------|------|
| ADC | `APP_ADC_GetPC0Value()` 只返回硬件层 `ADC_GetPC0Value()`；电压换算是真正应用逻辑 | 删除原始值转发，保留换算 | `Function/APP_ADC.c:3-21`；底层接口在 `HardWare/ADC/ADC.c:144-151`。 |
| DAC | `APP_DAC_SetValue()`、`APP_DAC_GetValue()`、回采值和回采电压都只是组合/转发 | 删除 `APP_DAC.c/.h` | `Function/APP_DAC.c:4-21`；底层 DAC 在 `HardWare/DAC/DAC.c:3-31`，回采在 `HardWare/ADC/ADC.c:149-151`。 |
| Flash | `APP_FLASH_Init()`、`ReadID()`、`EraseSector()`、`Read()` 是直通；`APP_FLASH_Write()` 负责容量检查和跨页拆分 | 删除直通函数，保留跨页写入 | `Function/APP_FLASH.c:3-64`；底层接口在 `HardWare/FLASH/FLASH.c:123-214`。 |
| USART0 | `My_Printf()` 负责字符串长度检查和发送，`Uart_Task()` 是用户任务；忙状态和等待函数只是直通 | 保留 `My_Printf()`、`Uart_Task()`，删除 `APP_UART_IsSending()`、`APP_UART_WaitSendDone()` | `Function/APP_UART.c:3-34`；硬件接口在 `HardWare/USART/USART.c:234-307`。 |
| RS485 | `RS485_Printf()` 负责字符串检查和发送，`RS485_Task()` 是用户任务；`RS485_SendBytes()`、忙状态和等待函数只是直通 | 保留字符串发送和任务，删除直通函数；二进制发送直接调用 `USART1_DMA_Send()` | `Function/APP_RS485.c:5-40`；硬件接口在 `HardWare/USART/USART.c:309-382`。 |
| OLED | 行复制、行宽限制、数字坐标检查和启动画面是应用逻辑；清屏和刷新函数只是直通 | 保留行显示、数字显示、启动画面；删除 `APP_OLED_Clear()`、`APP_OLED_Refresh()` | `Function/APP_OLED.c:31-115`；底层接口在 `HardWare/OLED/OLED.c:154-180`。 |
| KEY | 结构体、消抖、单击、双击、长按、组合键和事件队列是完整 APP 状态机 | 保留 | `Function/APP_KEY.c:12-320`。 |
| LED | `APP_LED_Task()` 修改逻辑状态并调用 `led_disp()` | 保留 | `Function/APP_LED.c:3-10`；硬件显示接口在 `HardWare/LED/LED.c:17-31`。 |

### 3.2 工程与课件现状

| 调查项 | 结论 | 依据 |
|--------|------|------|
| 公共头文件 | 包含 `APP_DAC.h` 等 APP 入口 | `HeaderFiles/HeaderFiles.h:25-32`。 |
| EIDE 工程 | 登记 `APP_ADC.c`、`APP_DAC.c`、`APP_FLASH.c`、`APP_UART.c`、`APP_RS485.c`、`APP_OLED.c` | `.eide/eide.yml:30-40`。 |
| Keil 工程 | 登记 `APP_DAC.c` 等 Function 文件 | `Epiphany_GD32_CIMC.uvprojx:448-490`。 |
| ADDA 课件 | 使用已删除的 `APP_DAC_*` 和 `APP_ADC_GetPC0Value()` | `HTML+Markdown/嵌入式开发11：ADDA/HTML/index.html:23-224`。 |
| UART 课件 | 使用将删除的忙状态、等待和 `RS485_SendBytes()` 接口 | `HTML+Markdown/嵌入式开发09：UART/HTML/index.html:23-547`；Markdown 中也有 `RS485_SendBytes()`。 |
| OLED 课件 | 使用将删除的 `APP_OLED_Clear()`、`APP_OLED_Refresh()` | `HTML+Markdown/嵌入式开发12：Oled/HTML/index.html:44-375`。 |
| 其他课件 | 低功耗和协议 Markdown 使用 `RS485_SendBytes()` 描述 | `HTML+Markdown/嵌入式开发：低功耗与唤醒/Markdown/...:847`、`HTML+Markdown/嵌入式开发10：Modbus与自定义协议/Markdown/...:150`。 |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口 | 本次处理 | 若新增，为何不能复用 |
|----------|--------------------|----------|----------|---------------------|
| 前端组件 / 页面模式 | 是 | `D:/desktop/2027年CIMC培训/HTML+Markdown/<课程>/HTML/index.html` 现有课程结构 | 复用各课程既有页面，只替换接口和代码链路 | |
| 共享状态 / hooks / 工具函数 | 是 | `HardWare/ADC`、`DAC`、`FLASH`、`USART`、`OLED`；保留 `APP_KEY`、`APP_LED`、`APP_OLED` 行处理、`APP_ADC` 换算、`APP_FLASH` 跨页写入 | 删除机械转发，直接复用已有底层接口 | |
| 后端 Service / Mapper | 否 | 不涉及 | 不涉及 | |
| 权限 / 审计 / 异常 / 日志 | 否 | 不涉及 | 不涉及 | |
| 数据库脚本 / 测试数据 | 否 | 不涉及 | 不涉及 | |
| 文档模板 / 流程文档 | 是 | 现有 ADDA、UART、OLED、协议和低功耗课程 Markdown/HTML | 同步改写受影响课程的调用链、代码块和实验步骤 | |

## 五、设计方案

### 5.1 推荐方案

按“纯转发删除、业务逻辑保留”执行一次全工程清理：

1. 删除 `APP_DAC.c/.h`，从 `HeaderFiles.h`、EIDE 和 Keil 工程登记中移除。
2. `APP_ADC.c/.h` 删除 `APP_ADC_GetPC0Value()`，电压函数直接调用 `ADC_GetPC0Value()`。
3. `APP_FLASH.c/.h` 删除初始化、读 ID、扇区擦除和直接读取的 APP 转发，只保留有跨页拆分与参数校验的 `APP_FLASH_Write()`；`Function.c` 直接调用 `FLASH_Init()`。
4. `APP_UART.c/.h` 删除发送忙状态和等待直通；`My_Printf()` 和 `Uart_Task()` 保留。
5. `APP_RS485.c/.h` 删除二进制发送、忙状态和等待直通；`RS485_Printf()` 直接调用 `USART1_DMA_Send()`，`RS485_Task()` 保留。
6. `APP_OLED.c/.h` 删除清屏和刷新直通；课件中的清屏/刷新直接调用 `OLED_Clear()`、`OLED_Refresh()`，行显示和数字显示 APP 接口保留。
7. 同步修改 ADDA、UART、OLED、Modbus、低功耗相关 Markdown/HTML，并更新能力地图中的复用入口和边界。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 删除全部 APP 文件 | 所有用户函数都直接调用硬件层 | 会删除按键状态机、LED 任务、OLED 格式化、ADC 换算、Flash 跨页处理和字符串发送等真实应用逻辑，违反项目分层约定。 |
| 继续保留所有 APP 包装 | 即使只转发也保留统一命名 | 用户已经明确不再重复工程内已有代码；会继续造成接口、工程登记和课件重复。 |
| 只修改 HTML，不修改源码 | 课件先改，工程接口不动 | 会导致课件和实际编译入口不一致，无法作为授课代码依据。 |

### 5.3 复用与新增边界

- 本次复用：所有现有 `HardWare` 驱动；KEY、LED、OLED 行/数字显示、ADC 电压换算、Flash 跨页写入、UART/RS485 字符串任务。
- 本次扩展：把保留的 APP 逻辑改为直接调用硬件接口；同步更新课件的调用链和示例。
- 本次新增：无新外设、无新依赖、无新的业务功能。
- **明确不做：** 不新增 DMA、波形、滤波、协议接收、Flash 掉电保护、按键控制 DAC 或新的 APP 包装层。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| 前端页面 | 是 | ADDA、UART、OLED、Modbus、低功耗课程中受影响的接口说明、代码块和实验步骤。 |
| 后端接口 | 否 | 不涉及。 |
| 数据库 | 否 | 不涉及。 |
| 权限 | 否 | 不涉及。 |
| 脚本 / 配置 | 是 | `.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx`、`HeaderFiles.h`。 |
| 项目文档 | 是 | 能力地图及相关课程 Markdown。 |
| API 文档 | 是 | 删除的 APP 直通函数不再作为现行接口讲解。 |
| 流程文档 | 是 | 本设计完成后作为实施依据并在完成后归档。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| 工程外部代码引用被删接口 | 当前工程目录之外存在旧调用 | 链接失败 | 实施前对当前工程和课件全文搜索；旧任务文档只作历史档案，不作为现行调用。 |
| APP 业务误删 | 把真正的状态机/换算误判为转发 | 用户逻辑丢失 | 按上表逐函数判定，只删除函数体仅调用一个底层函数且无业务处理的接口。 |
| 工程登记不同步 | 只修改一个 IDE 工程 | IDE 显示或编译文件不一致 | 同时检查 EIDE YAML 和 Keil XML，并解析工程登记。 |
| 课件残留旧接口 | 多课程页面没有同步 | 授课示例无法编译 | 对所有课程 Markdown/HTML 搜索删除清单中的符号，要求 0 命中。 |

- **回滚方案：** 保留本次工作区 diff；需要恢复时仅恢复本次列出的源码、工程登记和课件文件，不执行 `git reset --hard`，不覆盖 `.eide/eide.yml` 的其他用户修改。

## 八、验收标准

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| 纯转发清理 | 对当前工程 `Function/HardWare/HeaderFiles` 和 `HTML+Markdown` 搜索删除清单中的接口 | 工程和现行课件均为 0 命中 | `rg` -> 工程 0 命中，课程 0 命中 | ✅ |
| 工程登记 | 解析 `Epiphany_GD32_CIMC.uvprojx` 和 `.eide/eide.yml` | `APP_DAC.c` 不再登记；受影响的 50 个 C/H/S 源文件均存在，EIDE 也不再登记 `APP_DAC.c` | XML 源文件路径检查 PASS；50 个源文件；APP_DAC 登记 0 | ✅ |
| 静态编译检查 | `arm-none-eabi-gcc -fsyntax-only -Wall -Wextra -Werror -Wno-missing-braces`，覆盖受影响 APP、Function 和 HardWare C 文件 | 返回码 0 | `ARM_GCC_SYNTAX_CHECK=PASS`；`-Wno-missing-braces` 仅屏蔽既有 OLED 字库初始化警告 | ✅ |
| 课件同步 | 对 `HTML+Markdown` 全文搜索删除清单中的符号 | 现行课程 0 命中；代码块调用与工程实际接口一致 | `CURRENT_COURSE_OLD_INTERFACE_HITS=0` | ✅ |
| 关键业务保留 | 搜索 `APP_Key_Task`、`APP_LED_Task`、`APP_OLED_ShowLine8`、`APP_ADC_CodeToVoltage`、`APP_FLASH_Write`、`My_Printf`、`RS485_Printf` | 这些业务接口仍存在，未被清理误删 | 工程接口搜索结果均有定义；静态检查通过 | ✅ |

## 九、实现前结论

- [x] 可以进入实现。
- [ ] 需要先补充调查。
- [ ] 需要用户确认业务口径。
- [x] 建议按 ADC/DAC/Flash、UART/RS485、OLED/课件同步三个批次实施并分别验证。
- [ ] 用户已确认降级为轻量流程，并已记录跳过项和剩余风险。

## 十、实施结果

- 推荐方案：全工程按“纯转发删除、业务逻辑保留”清理，并同步所有受影响课程 Markdown/HTML。
- 复用：现有硬件层和真实 APP 业务逻辑。
- 新增（含理由）：无。
- 明确不做：不删除按键、LED、OLED 行格式化、ADC 换算、Flash 跨页写入和字符串发送等真实业务。
- 主要风险：多文件接口清理、工程登记同步、课件残留旧符号；均有全文搜索、编译和工程解析验收。
- 实施批次：ADC/DAC/Flash、UART/RS485、OLED/课件同步，均已完成。
- 历史档案：`docs/历史档案/任务归档` 中保留旧接口记录，作为历史设计证据，不属于现行工程和现行课件接口。
- 未执行：未修改无关的 `01 Readme/Readme.txt` 工程登记问题；当前 Keil XML 可解析，受影响源文件登记检查通过。

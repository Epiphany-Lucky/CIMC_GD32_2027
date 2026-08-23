# KEY1 单击调节 DAC 并保存到 Flash 实现设计

## 文档定位

- 类型：实现前设计
- 来源需求：用户要求“单次点击按键1使 DAC 从 0 开始递增，每次增加 1000 并保存到 Flash；初始化读取 Flash 数据；超过 DAC 范围时归 0”。
- 复杂度：中等
- 状态：已实施
- 最后更新：2026-08-21

## 一、当前理解

KEY1 的单击事件作为唯一触发条件。系统启动时从外部 GD25Q40E Flash 恢复上一次保存的 DAC 编码；如果没有有效记录，则使用 0。每次 KEY1 单击后执行：

```text
当前 DAC 值 + 1000
如果结果 > 4095，则结果 = 0
将新值保存到 Flash
更新 DAC 输出
```

## 二、复杂度判定

| 硬条件 | 命中 | 依据 |
|---|---|---|
| H1 涉及文件 ≥5 | 否 | 计划修改 `APP_DAC.c`、`APP_DAC.h`、`Function.c` 共 3 个工程文件 |
| H2 改数据库结构 | 否 | 不涉及数据库 |
| H3 新增/改对外接口 | 是 | 将在 `APP_DAC.h` 增加 `APP_DAC_Init()` 和 `APP_DAC_Task()` |
| H4 涉及权限/鉴权 | 否 | 不涉及 |
| H5 涉及资金/订单/库存 | 否 | 不涉及 |
| H6 改公共模块 | 否 | 复用已有 Key、DAC、Flash APP 接口，不修改公共底层库 |
| H7 引入新依赖 | 否 | 复用当前工程已有模块 |
| H8 跨端协同 | 否 | 仅固件工程 |
| H9 改构建/部署/CI | 否 | 不新增源文件，不修改工程配置 |
| H10 业务口径不明 | 是 | 用户未指定 Flash 参数保存地址，需要明确保留扇区 |

- 命中条数：2
- 判定结果：中等
- 用户确认降级：否

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|---|---|---|
| 按键事件 | 已有结构体事件队列，支持 `APP_KEY_EVENT_CLICK` 和 `key_id` | `../Function/APP_KEY.h` 的事件枚举和 `APP_Key_GetEvent()`；`../Function/APP_KEY.c` 的事件队列实现 |
| KEY1 映射 | KEY1 为 `KEY1_ID=1`，硬件引脚为 PE7，低电平有效 | `../HardWare/KEY/KEY.h` 的 `KEY1_ID`、`KEY1_GPIO_PIN` |
| DAC 编码范围 | 12 位，范围为 0～4095 | `../HardWare/DAC/DAC.h` 的 `DAC_12BIT_MAX_VALUE`；`../HardWare/DAC/DAC.c` 的限幅逻辑 |
| DAC APP | 已有 DAC 设置、读取和 ADC 回采接口 | `../Function/APP_DAC.c`、`../Function/APP_DAC.h` |
| Flash APP | 已有显式扇区擦除、连续写入和连续读取接口 | `../Function/APP_FLASH.c`、`../Function/APP_FLASH.h` |
| 调度框架 | `APP_Key_Task` 已以 10 ms 周期运行，新增 DAC APP 任务可复用同一调度表 | `../Function/Function.c` 的 `Scheduler_Task[]` |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口 | 本次处理 | 若新增，为何不能复用 |
|---|---|---|---|---|
| Key 原始输入 | 是 | `../HardWare/KEY/KEY.c/.h` | 复用 | |
| Key 事件状态机 | 是 | `../Function/APP_KEY.c/.h` | 复用 `APP_Key_GetEvent()` | |
| DAC 输出 | 是 | `../HardWare/DAC/DAC.c/.h`、`../Function/APP_DAC.c/.h` | 扩展 APP 层 | |
| 外部 Flash 读写 | 是 | `../HardWare/FLASH/FLASH.c/.h`、`../Function/APP_FLASH.c/.h` | 复用现有接口，新增参数日志策略 | |
| 调度框架 | 是 | `../Function/Function.c` | 扩展任务和初始化调用 | |
| 第三方依赖 | 不涉及 | | 不涉及 | |

## 五、设计方案

### 5.1 推荐方案

在 `APP_DAC.c` 中增加 DAC 参数恢复和按键处理：

1. `APP_DAC_Init()` 扫描 Flash 参数记录，找到最后一条有效 DAC 编码；没有有效记录时使用 0。
2. `APP_DAC_Task()` 从 Key 事件队列取出事件，只响应 `KEY1_ID` 的 `APP_KEY_EVENT_CLICK`。
3. 新值按 `current + 1000` 计算；大于 `4095` 时改为 0。
4. 新值写入 Flash 成功后，再调用 `APP_DAC_SetValue()` 更新 DAC 输出。
5. 启动时恢复出的值调用 `APP_DAC_SetValue()`。

为了避免每次按键都擦除同一扇区，采用 4 字节追加日志记录：

```c
typedef struct
{
    uint16_t dac_code;
    uint16_t check_code;
} APP_DAC_FLASH_RECORD;
```

其中 `check_code = (uint16_t)~dac_code`。每次单击向下一个空记录写入，初始化时扫描并采用最后一条有效记录。扇区写满后才擦除整个扇区，再写入当前值。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|---|---|---|
| 每次单击都擦除后写固定地址 | 每次按键先擦除 DAC 参数扇区，再把新值写到同一地址 | 擦除粒度为 4KB，频繁擦除会增加 Flash 磨损，并使按键响应长时间阻塞 |
| 在 `APP_KEY.c` 中直接修改 DAC | Key 事件检测完成后直接调用 DAC 和 Flash | 破坏现有分层；Key APP 应只产生事件，DAC 业务应放在 `APP_DAC.c` |
| 在 `SysTick` 中断中执行 Flash 写入 | 在 1ms 中断内保存参数 | Flash 擦除/写入耗时不可控，会阻塞系统时基和其他业务 |

### 5.3 复用与新增边界

- 本次复用：已有 Key 单击事件、DAC 12 位输出、Flash 读写、SysTick 调度。
- 本次扩展：`APP_DAC.c/.h` 增加初始化恢复和任务处理；`Function.c` 增加初始化及 10ms 任务登记。
- 本次新增：DAC 参数在 Flash 扇区内的追加记录策略。
- 明确不做：长按/双击调 DAC、DAC ADC 回采值保存、Flash DMA、自动写入测试字符串、HTML 课件更新。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|---|---|---|
| 前端页面 | 否 | 本次不更新 HTML |
| 后端接口 | 否 | 不涉及 |
| 数据库 | 否 | 不涉及 |
| 权限 | 否 | 不涉及 |
| 脚本 / 配置 | 否 | 不修改构建配置 |
| 项目文档 | 是 | 完成后归档本设计并更新能力地图说明 |
| API 文档 | 否 | 不涉及外部 API |
| 流程文档 | 否 | 不涉及 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|---|---|---|---|
| Flash 参数扇区与其他数据冲突 | 选择的参数地址已经被其他功能使用 | 可能覆盖已有数据 | 本次需确认保留 `0x000000～0x000FFF` 作为 DAC 参数扇区 |
| 单击事件存在双击判定延迟 | 当前 Key 高级事件模式需要等待双击窗口 | 单击响应约延迟 300ms | 复用现有 `APP_KEY_EVENT_CLICK` 语义，保持 Key 模块一致性 |
| Flash 写入失败 | SPI 接线、供电或 Flash 忙状态异常 | DAC 值不更新或不持久化 | 只有 Flash 写入返回成功后才更新 DAC；返回错误时保留原值 |

## 八、验收标准

| 验收项 | 验证操作 | 期望结果 |
|---|---|---|
| 首次启动 | 擦除参数扇区后复位 | DAC 输出编码为 0 |
| 第一次单击 KEY1 | 按下并释放 PE7 对应按键 | DAC 编码变为 1000，并写入 Flash |
| 连续单击 | 再单击两次 | DAC 编码依次为 2000、3000 |
| 越界处理 | 从 3000 再单击一次 | DAC 编码变为 4000；再次单击后回到 0 |
| 复位恢复 | 在任意值下复位，不触发按键 | DAC 恢复为 Flash 保存的最后一个值 |
| 记录校验 | 使用调试器读取 Flash 记录 | `check_code == (uint16_t)~dac_code` |
| 静态检查 | 使用 ARM GCC 对工程 C 文件执行语法检查 | 新增代码无错误 |

实际验收结果：

- `arm-none-eabi-gcc -fsyntax-only` 对 `uvprojx` 登记的 C 文件执行完成，退出码为 0。
- `Epiphany_GD32_CIMC.uvprojx` XML 解析通过。
- 新增 `APP_DAC_Init()`、`APP_DAC_Task()` 已在 `APP_DAC.h` 声明，并已接入 `Function.c` 初始化和 10ms 调度。
- 上板按键、DAC 输出和 Flash 掉电恢复尚未在当前环境执行，需烧录后人工验证。

## 九、待用户确认

推荐保留外部 Flash 的第一个 4KB 扇区，即地址范围 `0x000000～0x000FFF`，专门存放 DAC 参数追加记录。该扇区写满后才擦除重用。

是否确认使用这个 Flash 参数扇区并进入实现？

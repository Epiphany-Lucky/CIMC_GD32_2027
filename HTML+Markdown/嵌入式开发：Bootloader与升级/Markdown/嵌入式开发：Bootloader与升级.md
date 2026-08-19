# 嵌入式开发：Bootloader 与升级流程

## 课程定位

本课是四课系统工程扩展中的第四课，依据 081501 工程中的以下内容重新组织：

- 081501/APP/Driver/Bootloader/Bootloader_define.h
- 081501/APP/Driver/Bootloader/Bootloader.h
- 081501/APP/Driver/Bootloader/Bootloader.c
- 081501/APP/Driver/Bootloader/boot_param.h
- 081501/APP/Driver/Bootloader/boot_param.c
- 081501/APP/Driver/Bootloader/boot_flash.h
- 081501/APP/Driver/Bootloader/boot_flash.c
- 081501/Bootloader/Function/APP_Bootloader.h
- 081501/Bootloader/Function/APP_Bootloader.c
- 081501/Bootloader/Function/APP_Rollback.c
- 081501/APP/Protocol/Bootloader/boot_crc32.h
- 081501/APP/Protocol/Bootloader/boot_crc32.c
- 081501/APP/Function/APP_Task.c
- 081501/APP/Function/APP_Ascll.c
- 081501/Bootloader/Protocol/Send_Ask/Send_Ask.c

本课保留 Boot_Task、Boot_Update、Boot_RxBin、Boot_Install、Boot_JumpToApp、Boot_AppIsValid、Boot_ParamLoad、Boot_ParamSave、Boot_FlashErase、Boot_FlashWrite、Boot_Rollback_Process、Boot_Rollback_BackupCurrent 和 Boot_Crc32Calc 等工程定义名称，同时保留 BL_BOOT_START_ADDR、BL_PARAM_START_ADDR、BL_APP_START_ADDR、BL_BACKUP_START_ADDR、BL_STAGING_START_ADDR、BOOT_UPDATE_REQUESTED、BOOT_UPDATE_PACKAGE_READY、BOOT_UPDATE_INSTALLING、BOOT_UPDATE_FAILED、CMD_0502 和 CMD_0503 等关键定义。

代码按照“为什么需要 Bootloader—Flash 分区—向量表—跳转—参数状态—CRC—通信收包—暂存—安装—备份—回滚—应用协议”的顺序重新组织。页面中的工程函数片段标明了放置位置；完整可下载文件放在本课的 `示例代码/PC` 和 `示例代码/GD32` 目录，不再把不能运行的伪代码当成可执行示例。

## 学习目标

完成本课后，应当能够：

1. 解释 Bootloader 为什么是现场升级和失败恢复的基础。
2. 说明 Bootloader、APP、参数区、备份区和升级暂存区的职责。
3. 根据 Flash 分区计算地址范围，理解 APP 起始地址和链接配置的关系。
4. 解释 Cortex-M4 向量表第一个字和第二个字的含义。
5. 使用 Boot_AppIsValid() 检查栈顶地址、Thumb 位和复位向量范围。
6. 理解 Boot_JumpToApp() 为什么要清理 SysTick、NVIC 并设置 SCB->VTOR。
7. 使用 BootParam_t 在 APP 与 Bootloader 之间跨复位保存状态。
8. 理解参数 CRC、固件 CRC32、通信 CRC16 和包头魔数的区别。
9. 解释 Boot_FlashErase() 和 Boot_FlashWrite() 的地址、页边界和范围保护。
10. 使用 BW_COMMAND_UPDATE_REQUEST 让 APP 安全进入 Bootloader。
11. 理解 Send_Ask、RS485_Buffer、rx_buf、pkg_buf 和 STAGING 的数据流。
12. 使用 UP_OFF、UP_WAIT、UP_BIN 和 UP_READY 理解升级状态机。
13. 解释升级前为什么要备份当前 APP。
14. 使用 Boot_Install() 完成暂存包检查、擦除、写入、校验和复位。
15. 使用 Boot_Rollback_Process() 和 Boot_Rollback_BackupCurrent() 完成回滚。
16. 能够通过坏包、断电、地址错误和 CRC 错误实验验证升级安全性。

## 先把代码跑起来：两条验证路径

### 路径 A：PC 端直接编译

`示例代码/PC/bootloader_logic_demo.c` 不访问 GD32 的 FMC、NVIC 或真实 Flash，可以直接验证 CRC32、CRC16、Flash 地址范围、升级包魔数、长度和坏包拒绝。进入该目录后执行：

~~~powershell
gcc -std=c11 -Wall -Wextra -Werror bootloader_logic_demo.c -o bootloader_logic_demo.exe
./bootloader_logic_demo.exe
~~~

预期结果包括：

- 输出 APP CRC32 和通信帧 CRC16。
- 接受 Flash 首地址和末地址的合法范围，拒绝越界范围。
- 接受正确魔数和 CRC 的升级包。
- 修改魔数或 APP 数据后拒绝升级包。
- 最后一行是 `BOOTLOADER LOGIC DEMO: PASS`。

这一步只验证纯 C 算法和边界条件，不能替代真实 FMC 页擦除、写入和掉电实验。

### 路径 B：GD32F470 Bootloader 实机

下载以下完整文件，并放入现有 Bootloader 工程：

- `示例代码/GD32/boot_crc32.h` → `081501/Bootloader/Protocol/Bootloader/boot_crc32.h`
- `示例代码/GD32/boot_crc32.c` → `081501/Bootloader/Protocol/Bootloader/boot_crc32.c`
- `示例代码/GD32/boot_smoke_test.c` → `081501/Bootloader/Function/boot_smoke_test.c`

在 `081501/Bootloader/User/main.c` 中，放在 `Boot_Task()` 前调用 `Boot_SmokeTest()`。编译、下载后，使用 USART1/RS485 观察：

~~~c
System_Init();
Boot_Rollback_Process();
Boot_SmokeTest();
Boot_Task();
~~~

原理图与工程代码的验证映射如下：

| 功能 | 开发板网络 | 工程依据 |
|---|---|---|
| USART1 TX/RX | PA2/PA3 | `081501/Bootloader/HardWare/UART/Usart.c:187-214` |
| RS485 收发方向 | PA1，对应 485_CS | `081501/APP/Driver/USART/USART.c:187-214` |
| SWD 下载 | SWDIO、SWCLK、NRST | 原理图第 1 页 SWD/BOOT 区域 |
| BOOT 启动选择 | BOOT0、BOOT1 | 原理图第 1 页 BOOT 区域 |

### 代码应该怎样读

Bootloader 代码必须按照安全顺序讲解：

1. `Boot_FlashIsRangeValid()`：先限制地址和长度。
2. `Boot_AppIsValid()`：再检查 APP 的栈顶、Thumb 位和复位入口。
3. `Boot_ParamLoad()`：读取跨复位状态并验证参数 CRC。
4. `Boot_Crc32Calc()`/`Boot_Crc16Calc()`：明确每种 CRC 参与计算的字节范围。
5. `Boot_RxBin()`：接收数据、判断超时、检查缓冲区上限。
6. `Boot_FlashErase()`/`Boot_FlashWrite()`：先擦除、再写入、每次检查 FMC 返回值。
7. `Boot_Install()`：备份旧 APP，写入新 APP，写后重新计算 CRC 并检查向量表。
8. `Boot_Rollback_Process()`：失败时恢复 BACKUP，不能静默跳转未知 APP。

不要只复制某一段函数。`Boot_FlashWrite()` 依赖 GD32 FMC 库，`Boot_Update()` 依赖 `Send_Ask` 状态机，`Boot_Install()` 依赖参数、CRC、Flash 和回滚模块；授课时优先复制完整 GD32 示例文件，再逐段替换工程文件。

---

## 从零理解：为什么需要 Bootloader

没有 Bootloader 时，更新固件通常依靠调试器或下载器直接擦写芯片。开发阶段这样做很方便，但现场设备往往不能接调试器，升级过程还可能遇到通信中断、断电、文件损坏和版本不兼容。

如果 APP 正在运行区，升级工具直接擦除这个区域，就会产生一个危险窗口：

1. 旧 APP 已经被擦除。
2. 新 APP 还没有完整写入。
3. 设备突然断电。
4. 下次启动时既没有完整旧 APP，也没有完整新 APP。

Bootloader 的作用就是把这个危险过程拆开：

- Bootloader 固定在独立区域。
- 旧 APP 先备份到 BACKUP。
- 新包先放到 STAGING。
- 参数区记录当前升级阶段。
- 只有包完整、地址正确、CRC 正确时才安装。
- 安装失败时不盲目跳转。
- 需要时把 BACKUP 恢复到 APP 运行区。

可以把 Flash 想成一座工厂：

- Bootloader 是门卫和维修员。
- APP 是当前生产线程序。
- STAGING 是新程序的收货区。
- BACKUP 是旧程序的备用仓库。
- PARAM 是值班日志，记录正在发生什么。
- CRC 是验货结果。
- 向量表是程序启动时的第一张路线图。

### 升级系统必须解决五个问题

#### 怎么知道 APP 在哪里

需要固定的 Flash 分区和 APP 起始地址。这个地址还必须与 APP 工程的链接配置一致。

#### 怎么知道 APP 能启动

读取 APP 起始位置的初始栈指针和 Reset_Handler，检查栈顶是否属于合法 RAM，复位向量是否为 Thumb 地址，代码地址是否落在 APP 区域。

#### 怎么保证升级包没有损坏

需要长度、包头魔数、通信帧校验和固件整体 CRC32。任何单一检查都不能替代其他检查。

#### 断电怎么办

新固件先存入 STAGING，安装前把旧 APP 复制到 BACKUP，参数区记录安装状态。这样重新上电后 Bootloader 仍然有依据判断下一步。

#### 新 APP 失败怎么办

备份区保存升级前版本，回滚元数据保存备份长度和 CRC。Bootloader 检查备份有效后，将其恢复到 APP 区。

### 一个重要误解

CRC 正确不等于升级一定安全。CRC 只能说明参与计算的字节与发送方一致，还需要同时确认：

- 计算范围是否一致。
- 固件长度是否在分区范围内。
- 包头是否正确。
- APP 向量表是否有效。
- 写入地址是否正确。
- 参数状态是否可信。
- 安装过程中是否掉电。
- 写入后的 APP 是否重新校验。

---

## 一、Flash 分区：所有安全策略的地基

当前工程在 Bootloader_define.h 中定义 512 KB Flash，页面大小为 0x1000。各区域如下：

~~~text
0x08000000 ┌──────────────────────────┐
           │ BOOT · 64 KB             │
0x08010000 ├──────────────────────────┤
           │ PARAM · 4 KB             │
0x08011000 ├──────────────────────────┤
           │ APP RUN · 128 KB         │
0x08031000 ├──────────────────────────┤
           │ BACKUP · 128 KB          │
0x08051000 ├──────────────────────────┤
           │ STAGING · 128 KB         │
0x08071000 ├──────────────────────────┤
           │ 预留区域                 │
0x0807FFFF └──────────────────────────┘
~~~

### 地址定义

~~~c
#define BL_FLASH_BASE_ADDR       0x08000000UL
#define BL_FLASH_TOTAL_SIZE      0x00080000UL
#define BL_FLASH_END_ADDR        0x0807FFFFUL
#define BL_FLASH_PAGE_SIZE       0x00001000UL

#define BL_BOOT_START_ADDR       0x08000000UL
#define BL_BOOT_SIZE             0x00010000UL

#define BL_PARAM_START_ADDR      0x08010000UL
#define BL_PARAM_SIZE            0x00001000UL

#define BL_APP_START_ADDR        0x08011000UL
#define BL_APP_SIZE              0x00020000UL

#define BL_BACKUP_START_ADDR     0x08031000UL
#define BL_BACKUP_SIZE           0x00020000UL

#define BL_STAGING_START_ADDR    0x08051000UL
#define BL_STAGING_SIZE          0x00020000UL
~~~

### 地址边界计算

区域末地址：

~~~text
end = start + size - 1
~~~

APP 区末地址：

~~~text
0x08011000 + 0x00020000 - 1
= 0x08030FFF
~~~

BACKUP 从 0x08031000 开始，刚好接在 APP 区之后。分区之间不能重叠，也不能存在一个函数以为自己写 STAGING，实际却跨到了参数区的情况。

### 为什么 APP 起始地址不是 0x08000000

0x08000000 被 Bootloader 占用。APP 必须从 BL_APP_START_ADDR 开始链接和运行。APP 工程的 scatter 文件、链接脚本或下载配置必须设置相同的起始地址。

如果 APP 仍然按 0x08000000 链接：

- APP 向量表会覆盖 Bootloader 的向量表。
- Bootloader 读取 BL_APP_START_ADDR 得到的内容可能不是有效向量。
- APP 中的绝对地址和中断向量会不正确。
- 跳转后很容易进入 HardFault。

### 分区表是一个接口

地址定义不仅是 Bootloader 内部宏，也是以下对象之间的共同契约：

- Bootloader 工程。
- APP 工程链接配置。
- PC 升级工具。
- 固件打包工具。
- 参数校验。
- 回滚工具。
- 测试脚本。

任何一方修改分区后，其他一方都必须同步。

---

## 二、向量表：判断 APP 是否可以启动

Cortex-M4 映像开始位置通常是一张向量表，而不是 main()。

### 向量表前两个字

~~~text
BL_APP_START_ADDR + 0
        ↓
初始主栈指针 MSP

BL_APP_START_ADDR + 4
        ↓
Reset_Handler 地址
~~~

第一个字表示程序启动时 MSP 应该设置为什么。它必须位于合法的 SRAM 或 TCM 范围。

第二个字表示复位处理函数地址。Cortex-M4 使用 Thumb 指令，地址最低位必须为 1。检查时可以把最低位清除，再判断真实代码地址是否落在 APP 区。

### Boot_AppIsValid() 工程函数

~~~c
bool Boot_AppIsValid(void)
{
    uint32_t app_stack;
    uint32_t app_reset;
    uint32_t reset_addr;

    app_stack = *(volatile uint32_t *)BL_APP_START_ADDR;
    app_reset = *(volatile uint32_t *)
                (BL_APP_START_ADDR + 4UL);

    reset_addr = app_reset & ~1UL;

    if (!((app_stack >= BL_SRAM_START_ADDR &&
           app_stack <= BL_SRAM_END_ADDR) ||
          (app_stack >= BL_TCM_START_ADDR &&
           app_stack <= BL_TCM_END_ADDR)))
        return false;

    if ((app_reset & 1UL) == 0UL)
        return false;

    if ((reset_addr < BL_APP_START_ADDR) ||
        (reset_addr >= BL_APP_START_ADDR + BL_APP_SIZE))
        return false;

    return true;
}
~~~

### 三个检查分别防什么

#### 栈顶检查

如果第一个字是 0xFFFFFFFF，通常表示这一片 Flash 没有被有效写入。如果栈顶落在 Flash 或外设地址，也不能作为 MSP。

#### Thumb 位检查

如果最低位为 0，说明复位向量不是有效的 Thumb 入口。即使地址数值看起来落在 APP 区，也不能直接调用。

#### 复位地址范围检查

复位向量必须落在 APP 运行区，不能跳到 Bootloader、STAGING、BACKUP 或一个随机 RAM 地址。

### 向量合法不等于 APP 完整

Boot_AppIsValid() 只做启动结构检查。它不能替代：

- APP 长度检查。
- APP CRC32 检查。
- 固件版本检查。
- 参数状态判断。
- 写入后读回校验。

启动策略需要把这些条件组合起来。

---

## 三、Boot_JumpToApp()：切换 CPU 运行环境

APP 不是 Bootloader 中的普通函数。Bootloader 和 APP 可能使用不同的：

- 向量表。
- SysTick 配置。
- NVIC 中断使能。
- 主栈指针。
- 外设中断服务函数。
- 系统控制寄存器。

因此，跳转前要先清理 Bootloader 的运行环境。

### Boot_JumpToApp() 工程函数

~~~c
typedef void (*app_entry_t)(void);

void Boot_JumpToApp(void)
{
    uint32_t index;
    uint32_t app_stack;
    uint32_t app_reset;
    app_entry_t app_entry;

    app_stack = *(volatile uint32_t *)BL_APP_START_ADDR;
    app_reset = *(volatile uint32_t *)
                (BL_APP_START_ADDR + 4UL);
    app_entry = (app_entry_t)app_reset;

    __disable_irq();

    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL  = 0U;

    for (index = 0U; index < 8U; index++)
    {
        NVIC->ICER[index] = 0xFFFFFFFFUL;
        NVIC->ICPR[index] = 0xFFFFFFFFUL;
    }

    SCB->VTOR = BL_APP_START_ADDR;

    __set_CONTROL(0U);
    __set_PSP(0U);
    __set_MSP(app_stack);

    __DSB();
    __ISB();

    __enable_irq();
    app_entry();

    while (1)
    {
    }
}
~~~

### 每一步的作用

1. 关闭中断，避免 Bootloader 中断干扰 APP 启动。
2. 清除 SysTick 控制、重载值和当前值。
3. 关闭 NVIC 中断使能。
4. 清除 NVIC 挂起位。
5. 把 SCB->VTOR 改成 APP 向量表地址。
6. 清除 PSP，使用 MSP。
7. 设置 APP 的初始栈。
8. 使用 DSB 和 ISB 确保寄存器和指令流水同步。
9. 跳转到 APP 的 Reset_Handler。

调用者必须在这之前执行 Boot_AppIsValid()。Boot_JumpToApp() 只负责环境切换，不负责验证未知映像。

---

## 四、BootParam_t：跨复位传递升级状态

APP 不能依靠普通 RAM 变量告诉 Bootloader “我想升级”。执行 NVIC_SystemReset() 后，RAM 中的变量不应被视为可靠协议。

当前工程把状态写入 PARAM 区，使用 BootParam_t 记录：

~~~c
typedef struct
{
    uint32_t version;
    uint32_t update_state;

    uint32_t device_id;
    uint32_t baudrate;

    uint32_t package_size;
    uint32_t package_crc32;

    uint32_t app_size;
    uint32_t app_crc32;

    uint32_t app_run_addr;
    uint32_t app_backup_addr;
    uint32_t package_addr;

    uint32_t update_count;
    uint32_t fail_count;
    uint32_t last_error;
    uint32_t huigun_flag;
    uint32_t param_crc32;
} BootParam_t;
~~~

### 重要字段

| 字段 | 作用 |
|---|---|
| version | 参数结构版本，结构变更后可以拒绝旧布局 |
| update_state | 当前升级状态 |
| device_id | 复位后恢复通信目标地址 |
| baudrate | Bootloader 初始化 USART1 的波特率 |
| package_size | 暂存包大小 |
| package_crc32 | 暂存包 CRC32 |
| app_size | 当前 APP 大小 |
| app_crc32 | 当前 APP CRC32 |
| app_run_addr | 运行区地址，必须匹配 BL_APP_START_ADDR |
| app_backup_addr | 备份区地址，必须匹配 BL_BACKUP_START_ADDR |
| package_addr | 暂存区地址，必须匹配 BL_STAGING_START_ADDR |
| update_count | 成功安装次数 |
| fail_count | 失败次数 |
| last_error | 最近一次错误 |
| huigun_flag | 是否请求手动回滚 |
| param_crc32 | 参数结构自身 CRC |

### 状态值

~~~c
#define BOOT_UPDATE_IDLE
#define BOOT_UPDATE_REQUESTED
#define BOOT_UPDATE_PACKAGE_READY
#define BOOT_UPDATE_INSTALLING
#define BOOT_UPDATE_FAILED
~~~

可以把状态看成一张跨复位的流程记录：

~~~text
IDLE
  ↓ APP 请求升级并复位
REQUESTED
  ↓ Bootloader 收包完成
PACKAGE_READY
  ↓ 收到安装命令
INSTALLING
  ↓ 写入并校验成功
IDLE
~~~

任何一步失败，都应该写入 FAILED 和 last_error，不能假装又回到 IDLE。

### Boot_ParamIsValid() 工程函数

~~~c
static bool Boot_ParamIsValid(const BootParam_t *param)
{
    if (param == NULL)
        return false;

    if (param->version != BOOT_PARAM_VERSION)
        return false;

    if (param->update_state > BOOT_UPDATE_FAILED)
        return false;

    if (param->device_id == 0U ||
        param->device_id >= 0xFFFFU)
        return false;

    if (!Boot_IsBaudrateValid(param->baudrate))
        return false;

    if (param->app_run_addr != BL_APP_START_ADDR ||
        param->app_backup_addr != BL_BACKUP_START_ADDR ||
        param->package_addr != BL_STAGING_START_ADDR)
        return false;

    if (param->package_size > BL_STAGING_SIZE ||
        param->app_size > BL_APP_SIZE)
        return false;

    if (Boot_ParamCalcCrc(param) !=
        param->param_crc32)
        return false;

    return true;
}
~~~

Boot_ParamLoad() 读取参数页后，如果参数无效，会调用 Boot_ParamSetDefault() 生成默认参数并返回 false。Boot_Task() 再调用 Boot_ParamSave() 写回。这样参数页损坏不会直接让 Bootloader 使用随机地址和随机状态。

---

## 五、Flash 擦除和写入：边界优先

GD32 Flash 不能像 RAM 一样直接覆盖。擦除通常以页为单位，写入还要符合编程宽度和状态等待规则。

### Boot_FlashIsRangeValid() 工程函数

~~~c
static bool Boot_FlashIsRangeValid(uint32_t start_addr,
                                   uint32_t size)
{
    uint32_t end_addr;

    if (size == 0U)
        return false;

    if (start_addr < BL_FLASH_BASE_ADDR)
        return false;

    end_addr = start_addr + size - 1U;

    if (end_addr > BL_FLASH_END_ADDR)
        return false;

    return true;
}
~~~

### Boot_FlashErase()

Boot_FlashErase() 的逻辑是：

1. 检查起始地址和长度。
2. 把起始地址向下对齐到页边界。
3. 把结束地址向下对齐到页边界。
4. 解锁 FMC。
5. 清除 FMC 状态标志。
6. 逐页调用 fmc_page_erase()。
7. 每页检查 FMC_READY。
8. 重新上锁。

~~~c
bool Boot_FlashErase(uint32_t start_addr,
                     uint32_t size)
{
    uint32_t page_addr;
    uint32_t end_addr;

    if (!Boot_FlashIsRangeValid(start_addr, size))
        return false;

    page_addr = start_addr -
                (start_addr % BL_FLASH_PAGE_SIZE);

    end_addr = start_addr + size - 1U;
    end_addr -= end_addr % BL_FLASH_PAGE_SIZE;

    fmc_unlock();

    while (page_addr <= end_addr)
    {
        if (fmc_page_erase(page_addr) != FMC_READY)
        {
            fmc_lock();
            return false;
        }

        page_addr += BL_FLASH_PAGE_SIZE;
    }

    fmc_lock();
    return true;
}
~~~

### Boot_FlashWrite()

当前工程的 Boot_FlashWrite() 会先按 32 位写入，再用字节写入处理尾部：

~~~c
bool Boot_FlashWrite(uint32_t start_addr,
                     const uint8_t *data,
                     uint32_t size)
{
    uint32_t write_addr = start_addr;

    if (data == NULL ||
        !Boot_FlashIsRangeValid(start_addr, size))
        return false;

    fmc_unlock();

    while (((write_addr & 3U) == 0U) &&
           (size >= 4U))
    {
        uint32_t word_data;

        word_data = (uint32_t)data[0] |
                    ((uint32_t)data[1] << 8) |
                    ((uint32_t)data[2] << 16) |
                    ((uint32_t)data[3] << 24);

        if (fmc_word_program(write_addr,
                             word_data) != FMC_READY)
        {
            fmc_lock();
            return false;
        }

        write_addr += 4U;
        data += 4U;
        size -= 4U;
    }

    while (size > 0U)
    {
        if (fmc_byte_program(write_addr,
                             *data) != FMC_READY)
        {
            fmc_lock();
            return false;
        }

        write_addr++;
        data++;
        size--;
    }

    fmc_lock();
    return true;
}
~~~

### 参数页为什么要使用 page_cache

参数页中除了 BootParam_t，还可能有回滚元数据。Boot_ParamSave() 先读取整页到 page_cache，修改内存中的参数，再擦除整页并写回整页，避免保存普通参数时破坏回滚信息。

擦除范围扩展到页边界，因此调用者不能随意把包含其他内容的区域传给 Boot_FlashErase()。

---

## 六、CRC32、CRC16 和魔数

升级系统中三种检查各有职责。

### 魔数

工程定义：

~~~c
#define BL_PACKAGE_MAGIC_SIZE       4U
#define BL_PACKAGE_MAGIC_BYTE0      0x5AU
#define BL_PACKAGE_MAGIC_BYTE1      0xA5U
#define BL_PACKAGE_MAGIC_BYTE2      0xC3U
#define BL_PACKAGE_MAGIC_BYTE3      0x3CU
~~~

魔数只用于快速判断一段数据是否像升级包，不是加密，也不是完整性证明。

### 长度

package_size、app_size 和 pkg_len 限制数据边界：

- 包不能超过 STAGING 区。
- APP 不能超过 APP 区。
- 去掉 4 字节包头后，APP 长度必须大于 0。
- 地址加长度时要避免整数溢出。

### CRC32

Boot_Crc32Calc() 用于：

- 参数结构 CRC。
- 固件整体 CRC。
- APP 运行区 CRC。
- BACKUP 区 CRC。
- 回滚元数据 CRC。

~~~c
uint32_t Boot_Crc32Update(uint32_t crc,
                          const uint8_t *data,
                          uint32_t size)
{
    uint32_t i;
    uint32_t bit;

    for (i = 0U; i < size; i++)
    {
        crc ^= data[i];

        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 1U) != 0U)
                crc = (crc >> 1) ^
                      0xEDB88320UL;
            else
                crc >>= 1;
        }
    }

    return crc;
}

uint32_t Boot_Crc32Final(uint32_t crc)
{
    return crc ^ 0xFFFFFFFFUL;
}

uint32_t Boot_Crc32Calc(const uint8_t *data,
                        uint32_t size)
{
    return Boot_Crc32Final(
        Boot_Crc32Update(BOOT_CRC32_INIT,
                         data,
                         size));
}
~~~

### CRC16

Boot_Crc16Calc() 用于通信帧解析。它只验证一帧传输内容，不能代替固件整体 CRC32。

发送端和 Bootloader 必须约定：

- CRC 初值。
- 多项式。
- 是否输入/输出反射。
- 最终异或值。
- 计算范围。
- 字节发送顺序。

如果发送端对整个文件计算 CRC，而 Bootloader 只对去掉包头后的 APP 计算 CRC，两边结果一定不同，即使多项式完全一样。

---

## 七、APP 如何安全请求进入 Bootloader

APP 不应直接调用 Boot_JumpToApp() 让自己跳走。正常业务可能正在：

- 发送 RS485 应答。
- 写入 SD 卡日志。
- 保存 Flash 参数。
- 更新 OLED。
- 处理 DMA 接收。

当前工程采用：

~~~text
BW_COMMAND_UPDATE_REQUEST
        ↓
bw_update_pending
        ↓
保存 BOOT_UPDATE_REQUESTED
        ↓
等待通信收尾
        ↓
NVIC_SystemReset()
        ↓
Boot_Task()
~~~

### APP_Task.c 的升级请求插入片段

~~~c
case BW_COMMAND_UPDATE_REQUEST:
    if (bw_request.content_len != 0U)
    {
        bw_send_error();
    }
    else
    {
        bw_send_ok(bw_request.command);
        bw_update_pending = 1U;
    }
    return 1U;

/* 通信空闲后执行 */
if (bw_update_pending != 0U)
{
    BootParam_t parameter;

    bw_update_pending = 0U;

    if (!Boot_ParamLoad(&parameter))
        Boot_ParamSetDefault(&parameter);

    parameter.device_id = bw_device_id;
    parameter.baudrate = bw_get_baudrate();
    parameter.update_state =
        BOOT_UPDATE_REQUESTED;

    if (Boot_ParamSave(&parameter))
    {
        delay_1ms(50U);
        NVIC_SystemReset();
    }
}
~~~

### 为什么参数中必须写 BOOT_UPDATE_REQUESTED

复位后，Bootloader 需要知道这次启动的目的：

- 如果是普通上电，等待短窗口后检查 APP 并跳转。
- 如果是升级请求，进入升级等待状态，等待上位机发送数据。

如果没有持久化状态，Bootloader 无法区分两种启动，可能刚启动就跳回旧 APP。

### 其他升级命令

APP_Task.h 中还定义：

~~~c
#define BW_COMMAND_UPDATE_PREPARE   0x0502U
#define BW_COMMAND_UPDATE_EXECUTE   0x0503U
#define BW_COMMAND_ROLLBACK         0x0504U
~~~

在当前工程中，实际接收和安装由 Bootloader 接管。APP 负责应答、保存状态和复位。

---

## 八、Boot_Task()：普通启动与升级启动

Boot_Task() 是 Bootloader 的启动入口。

### 普通启动路径

~~~text
Boot_ParamLoad()
        ↓
USART1_Init(baudrate)
        ↓
等待 BL_NORMAL_WAIT_MS
        ↓
Boot_AppIsValid()
        ↓
Boot_JumpToApp()
~~~

### 升级启动路径

~~~text
Boot_ParamLoad()
        ↓
发现 BOOT_UPDATE_REQUESTED
        ↓
进入 UP_WAIT
        ↓
等待 CMD_0502
        ↓
进入 UP_BIN
        ↓
接收数据并写入 STAGING
        ↓
进入 UP_READY
        ↓
等待 CMD_0503
~~~

### Boot_Task() 工程函数

~~~c
void Boot_Task(void)
{
    if (!Boot_ParamLoad(&g_boot_param))
        Boot_ParamSave(&g_boot_param);

    USART1_Init(g_boot_param.baudrate);

    if (g_boot_param.update_state !=
        BOOT_UPDATE_REQUESTED)
    {
        delay_1ms(BL_NORMAL_WAIT_MS);

        if (Boot_AppIsValid())
            Boot_JumpToApp();

        g_boot_param.last_error =
            BOOT_ERROR_APP_INVALID;
        Boot_ParamSave(&g_boot_param);

        while (1)
        {
        }
    }

    up_sta = UP_WAIT;
    wait_app = 1U;
    up_t0 = get_system_ms();
    bin_t = up_t0;
    pkg_len = 0U;
    up_id = (uint16_t)g_boot_param.device_id;

    ask_sta = ASK_IDLE;
    RS485_Flag = 0U;
    RS485_Len = 0U;

    RS485_Printf(
        "wait for update command (10s)......\r\n");
}
~~~

普通启动等待窗口不能过长，否则每次开机都明显变慢；不能过短，否则上位机来不及发送升级请求。当前工程使用 BL_NORMAL_WAIT_MS 和 BL_UPDATE_WAIT_MS 分开表示普通窗口和升级窗口。

---

## 九、Send_Ask、RS485 和 RAM 接收缓冲

Bootloader 的通信链路不是“串口收到一字节就直接写 Flash”。当前工程大致分为：

~~~text
USART1 + DMA
        ↓
RS485_Buffer / RS485_Len / RS485_Flag
        ↓
Send_Ask()
        ↓
ask_rx
        ↓
CMD_0502 / CMD_0503
        ↓
Boot_RxCopy()
        ↓
rx_buf
        ↓
pkg_buf
        ↓
BL_STAGING_START_ADDR
~~~

### 为什么不能在中断里做完整升级

中断里直接做大量 Flash 擦除和写入会导致：

- 中断占用时间过长。
- 丢失后续通信字节。
- RS485 收发方向无法及时切换。
- 状态机无法清晰处理超时。
- 复位和错误处理变复杂。

中断只负责接收和发布帧，Boot_Update() 在普通任务中复制和处理。

### Boot_RxCopy() 工程函数

~~~c
static bool Boot_RxCopy(uint16_t *length)
{
    uint16_t i;
    uint16_t count;

    if (RS485_Flag == 0U)
        return false;

    __disable_irq();

    count = RS485_Len;
    if (count > BIN_BUF_SIZE)
        count = BIN_BUF_SIZE;

    for (i = 0U; i < count; i++)
        rx_buf[i] = RS485_Buffer[i];

    RS485_Flag = 0U;
    RS485_Len = 0U;

    __enable_irq();

    *length = count;
    return count > 0U;
}
~~~

关闭中断的范围只应该覆盖共享缓冲区复制和标志清除，不能把整个 Flash 操作放进临界区。

---

## 十、Boot_RxBin()：接收、超时和暂存

Boot_RxBin() 在 UP_BIN 状态运行，主要处理：

- 复制一帧通信数据。
- 判断是否超过 BIN_BUF_SIZE。
- 追加到 pkg_buf。
- 更新最后接收时间 bin_t。
- 判断首包超时 BIN_START_MS。
- 判断包尾等待 BIN_END_MS。
- 检查魔数。
- 写入 STAGING。
- 保存 PACKAGE_READY 状态。

### Boot_RxBin() 工程函数

~~~c
static void Boot_RxBin(void)
{
    uint16_t len;
    uint16_t i;
    uint32_t now;
    uint32_t erase_len;

    now = get_system_ms();

    if (Boot_RxCopy(&len))
    {
        if ((pkg_len + len) > BIN_BUF_SIZE)
        {
            g_boot_param.last_error = BOOT_ERROR_RECEIVE_FAILED;
            g_boot_param.fail_count++;
            Boot_ParamSave(&g_boot_param);
            Boot_Err(up_id, CMD_0502);
            up_sta = UP_WAIT;
            wait_app = 0U;
            return;
        }

        for (i = 0U; i < len; i++)
            pkg_buf[pkg_len + i] = rx_buf[i];

        pkg_len += len;
        bin_t = now;
        return;
    }

    if (pkg_len == 0U)
    {
        if ((uint32_t)(now - bin_t) >= BIN_START_MS)
        {
            g_boot_param.last_error = BOOT_ERROR_RECEIVE_FAILED;
            g_boot_param.fail_count++;
            Boot_ParamSave(&g_boot_param);
            Boot_Err(up_id, CMD_0502);
            up_sta = UP_WAIT;
            wait_app = 0U;
        }
        return;
    }

    if ((uint32_t)(now - bin_t) < BIN_END_MS)
        return;

    if (!Boot_BufOk())
    {
        g_boot_param.update_state = BOOT_UPDATE_REQUESTED;
        g_boot_param.last_error = BOOT_ERROR_PACKAGE_INVALID;
        g_boot_param.fail_count++;
        Boot_ParamSave(&g_boot_param);
        Boot_Err(up_id, CMD_0502);
        up_sta = UP_WAIT;
        wait_app = 0U;
        return;
    }

    erase_len = ((pkg_len + BL_FLASH_PAGE_SIZE - 1U) /
                 BL_FLASH_PAGE_SIZE) * BL_FLASH_PAGE_SIZE;
    if (!Boot_FlashErase(BL_STAGING_START_ADDR, erase_len) ||
        !Boot_FlashWrite(BL_STAGING_START_ADDR, pkg_buf, pkg_len))
    {
        g_boot_param.last_error = BOOT_ERROR_RECEIVE_FAILED;
        g_boot_param.fail_count++;
        Boot_ParamSave(&g_boot_param);
        Boot_Err(up_id, CMD_0502);
        up_sta = UP_WAIT;
        wait_app = 0U;
        return;
    }

    g_boot_param.update_state = BOOT_UPDATE_PACKAGE_READY;
    g_boot_param.package_size = pkg_len;
    g_boot_param.package_crc32 = Boot_Crc32Calc(pkg_buf, pkg_len);
    Boot_ParamSave(&g_boot_param);
    Boot_Ok(up_id, CMD_0502);
    up_sta = UP_READY;
}
~~~

### RAM 缓冲方案的边界

当前工程使用 BIN_BUF_SIZE 作为固件累积缓冲上限。这份完整实现适合说明状态机，但它有明显边界：

- 升级包不能超过 RAM 缓冲容量。
- 整个包接收完才写入 STAGING。
- 长时间接收会占用较大 RAM。
- 断电前无法保留一个尚未完整的包。

如果未来固件超过这个容量，应改为分块写入 STAGING，并增加：

- 包序号。
- 块偏移。
- 块长度。
- 块 CRC。
- 已接收位图或最高连续偏移。
- 断点续传状态。

---

## 十一、魔数、长度和 STAGING 检查

### 魔数定义

~~~c
#define BL_PACKAGE_MAGIC_SIZE       4U
#define BL_PACKAGE_MAGIC_BYTE0      0x5AU
#define BL_PACKAGE_MAGIC_BYTE1      0xA5U
#define BL_PACKAGE_MAGIC_BYTE2      0xC3U
#define BL_PACKAGE_MAGIC_BYTE3      0x3CU
~~~

### Boot_BufOk() 工程函数

~~~c
static bool Boot_BufOk(void)
{
    if (pkg_len <= BL_PACKAGE_MAGIC_SIZE)
        return false;

    if (pkg_buf[0] != BL_PACKAGE_MAGIC_BYTE0)
        return false;
    if (pkg_buf[1] != BL_PACKAGE_MAGIC_BYTE1)
        return false;
    if (pkg_buf[2] != BL_PACKAGE_MAGIC_BYTE2)
        return false;
    if (pkg_buf[3] != BL_PACKAGE_MAGIC_BYTE3)
        return false;

    return true;
}
~~~

写入 STAGING 前还要计算擦除长度：

~~~c
erase_len =
    ((pkg_len + BL_FLASH_PAGE_SIZE - 1U) /
     BL_FLASH_PAGE_SIZE) *
    BL_FLASH_PAGE_SIZE;
~~~

这个计算必须在确认 pkg_len 没有溢出且不超过 BL_STAGING_SIZE 后进行。

### 写入成功后的参数状态

~~~c
g_boot_param.update_state =
    BOOT_UPDATE_PACKAGE_READY;
g_boot_param.package_size = pkg_len;
g_boot_param.package_crc32 =
    Boot_Crc32Calc(pkg_buf, pkg_len);

Boot_ParamSave(&g_boot_param);
~~~

如果 STAGING 写入失败，不能写 PACKAGE_READY。应该保存 BOOT_ERROR_RECEIVE_FAILED 或 BOOT_ERROR_COPY_FAILED，并回到等待状态。

---

## 十二、Boot_Install()：安装新 APP 的完整顺序

安装阶段会擦除 APP 运行区，是整个流程最危险的阶段。

### 安装步骤

1. 检查 STAGING 包头。
2. 计算 app_len 等于 pkg_len 减去包头大小。
3. 检查 app_len 大于 0 且不超过 BL_APP_SIZE。
4. 调用 Boot_Rollback_BackupCurrent() 备份旧 APP。
5. 写入 BOOT_UPDATE_INSTALLING。
6. 擦除 APP 区。
7. 跳过 4 字节包头，写入新 APP。
8. 计算写入后 APP CRC32。
9. 更新 app_size、app_crc32 和 update_count。
10. 调用 Boot_AppIsValid()。
11. 成功后复位启动新 APP。

### Boot_Install() 工程函数

~~~c
static bool Boot_Install(void)
{
    uint32_t app_len;
    const uint8_t *app;

    if (!Boot_PkgOk())
    {
        g_boot_param.last_error =
            BOOT_ERROR_PACKAGE_INVALID;
        return false;
    }

    app_len = pkg_len - BL_PACKAGE_MAGIC_SIZE;

    if ((app_len == 0U) ||
        (app_len > BL_APP_SIZE))
    {
        g_boot_param.last_error =
            BOOT_ERROR_PACKAGE_INVALID;
        return false;
    }

    app = (const uint8_t *)
           (BL_STAGING_START_ADDR +
            BL_PACKAGE_MAGIC_SIZE);

    if (!Boot_Rollback_BackupCurrent())
    {
        g_boot_param.last_error =
            BOOT_ERROR_COPY_FAILED;
        return false;
    }

    g_boot_param.update_state =
        BOOT_UPDATE_INSTALLING;
    Boot_ParamSave(&g_boot_param);

    if (!Boot_FlashErase(BL_APP_START_ADDR,
                         BL_APP_SIZE))
    {
        g_boot_param.last_error =
            BOOT_ERROR_COPY_FAILED;
        return false;
    }

    if (!Boot_FlashWrite(BL_APP_START_ADDR,
                         app,
                         app_len))
    {
        g_boot_param.last_error =
            BOOT_ERROR_COPY_FAILED;
        return false;
    }

    g_boot_param.update_state =
        BOOT_UPDATE_IDLE;
    g_boot_param.app_size = app_len;
    g_boot_param.app_crc32 =
        Boot_Crc32Calc(
            (const uint8_t *)BL_APP_START_ADDR,
            app_len);
    g_boot_param.update_count++;
    g_boot_param.last_error = BOOT_ERROR_NONE;

    Boot_ParamSave(&g_boot_param);

    return Boot_AppIsValid();
}
~~~

### 为什么跳过包头

STAGING 中的包格式可以是：

~~~text
偏移 0      4 字节魔数
偏移 4      APP 固件正文
~~~

APP 运行区需要的是向量表和代码正文，不能把包头 5A A5 C3 3C 当成 APP 的初始栈指针。因此安装地址从 STAGING + BL_PACKAGE_MAGIC_SIZE 开始。

### 安装失败的处理

Boot_Install() 失败时，应：

- 设置 last_error。
- 增加 fail_count。
- 保存 BOOT_UPDATE_FAILED。
- 保留 BACKUP 区。
- 不调用 Boot_JumpToApp()。
- 让 Bootloader 停在安全路径或执行回滚策略。

安装完成后通常执行 NVIC_SystemReset()，让新 APP 从自己的启动路径开始运行，而不是让 Bootloader 带着旧的外设状态直接跳转。

---

## 十三、升级前备份与回滚

回滚的核心是升级前保存当前有效 APP，以及保存备份的长度和 CRC。

### BootRollbackMeta_t

~~~c
typedef struct
{
    uint32_t magic;
    uint32_t size;
    uint32_t crc32;
    uint32_t meta_crc32;
} BootRollbackMeta_t;

static uint32_t Boot_RollbackMetaCrc(
    const BootRollbackMeta_t *meta)
{
    return Boot_Crc32Calc(
        (const uint8_t *)meta,
        (uint32_t)offsetof(
            BootRollbackMeta_t,
            meta_crc32));
}
~~~

### 备份流程

~~~c
bool Boot_Rollback_BackupCurrent(void)
{
    BootParam_t parameter;
    uint32_t size;
    uint32_t crc32;

    if (!Boot_ParamLoad(&parameter))
        return false;

    if (!Boot_AppIsValid())
        return false;

    size = parameter.app_size;

    if ((size == 0U) ||
        (size > BL_APP_SIZE) ||
        (Boot_Crc32Calc(
            (const uint8_t *)BL_APP_START_ADDR,
            size) != parameter.app_crc32))
    {
        size = BL_APP_SIZE;
    }

    crc32 = Boot_Crc32Calc(
        (const uint8_t *)BL_APP_START_ADDR,
        size);

    if (!Boot_FlashErase(BL_BACKUP_START_ADDR,
                         BL_BACKUP_SIZE))
        return false;

    if (!Boot_FlashWrite(BL_BACKUP_START_ADDR,
                         (const uint8_t *)BL_APP_START_ADDR,
                         size))
        return false;

    if (Boot_Crc32Calc(
            (const uint8_t *)BL_BACKUP_START_ADDR,
            size) != crc32)
        return false;

    return Boot_RollbackMetaSave(size, crc32);
}
~~~

### 回滚流程

1. APP 收到 BW_COMMAND_ROLLBACK。
2. 读取 BootParam_t。
3. 设置 huigun_flag 等于 BOOT_HUIGUN_REQUEST。
4. 保存参数并发送成功应答。
5. 延迟复位。
6. Bootloader 启动后调用 Boot_Rollback_Process()。
7. 加载 BootRollbackMeta_t。
8. 检查 magic、size、crc32 和 meta_crc32。
9. 检查 BACKUP 区 CRC。
10. 擦除 APP 区。
11. 把 BACKUP 写回 APP。
12. 再次计算 APP CRC。
13. 清除回滚标志并保存参数。
14. NVIC_SystemReset()。

### 回滚失败不能静默

如果备份元数据无效或 BACKUP CRC 错误，应保存：

- huigun_flag 清除。
- update_state 等于 BOOT_UPDATE_FAILED。
- last_error 等于 BOOT_ERROR_APP_INVALID 或 BOOT_ERROR_COPY_FAILED。
- fail_count 加一。

Bootloader 必须通过 RS485_Printf() 或 LED 状态让维护人员知道回滚没有成功。

---

## 十四、应用协议如何连接升级和回滚

协议层不应该直接擦 Flash。它只负责验证命令、保存状态和安排复位；真正的收包、暂存、安装和回滚由 Bootloader 状态机执行。

### 命令定义

~~~c
#define BW_COMMAND_UPDATE_REQUEST   0x0501U
#define BW_COMMAND_UPDATE_PREPARE   0x0502U
#define BW_COMMAND_UPDATE_EXECUTE   0x0503U
#define BW_COMMAND_ROLLBACK         0x0504U
~~~

### APP 侧升级请求

~~~c
if (command == BW_COMMAND_UPDATE_REQUEST)
{
    bw_send_ok(command);
    bw_update_pending = 1U;
}
~~~

### APP 侧回滚请求

~~~c
if (command == BW_COMMAND_ROLLBACK)
{
    BootParam_t parameter;

    if (!Boot_ParamLoad(&parameter))
    {
        bw_send_error();
    }
    else
    {
        parameter.huigun_flag =
            BOOT_HUIGUN_REQUEST;

        if (!Boot_ParamSave(&parameter))
        {
            bw_send_error();
        }
        else
        {
            bw_send_ok(command);
            bw_rollback_pending = 1U;
        }
    }
}
~~~

### 命令职责

| 命令 | 处理方 | 作用 |
|---|---|---|
| 0x0501 | APP | 请求进入 Bootloader |
| 0x0502 | Bootloader | 开始接收固件包 |
| 0x0503 | Bootloader | 安装已经接收完成的固件包 |
| 0x0504 | APP/Bootloader | 请求恢复最近一次有效 APP |
| 0x0505 | APP | 查询备份版本信息 |

Send_Ask() 负责 ASCII 十六进制帧解析和应答生成，不直接接触 Flash 地址。RS485_Printf() 用于输出等待、成功和错误状态。

---

## 十五、Boot_Update() 状态机

升级不是一个瞬间动作，而是一组有先后关系的状态。

### 状态定义

~~~c
#define UP_OFF    0U
#define UP_WAIT   1U
#define UP_BIN    2U
#define UP_READY  3U
~~~

### 状态含义

| 状态 | 含义 |
|---|---|
| UP_OFF | 升级功能关闭 |
| UP_WAIT | 等待上位机发送升级命令 |
| UP_BIN | 正在接收固件数据 |
| UP_READY | 完整包已经写入 STAGING，等待安装 |

### Boot_Update() 工程函数

~~~c
void Boot_Update(void)
{
    uint16_t id;
    uint16_t cmd;
    uint8_t type;

    if (up_sta == UP_OFF)
        return;

    if (up_sta == UP_BIN)
    {
        Boot_RxBin();
        return;
    }

    if ((up_sta == UP_WAIT) && (wait_app == 1U))
    {
        Boot_Show();

        if ((uint32_t)(get_system_ms() - up_t0) >= BL_UPDATE_WAIT_MS)
            Boot_GoApp();
    }

    Send_Ask((uint16_t)g_boot_param.device_id);
    if (ask_sta != ASK_PARSE)
        return;

    id = ask_rx.id;
    cmd = ask_rx.cmd;
    type = ask_rx.type;
    ask_sta = ASK_IDLE;

    if (id == ASK_ID_ALL)
        id = (uint16_t)g_boot_param.device_id;

    if (type != ASK_TYPE_CMD)
    {
        Boot_Err(id, cmd);
        return;
    }

    if (cmd == CMD_0502)
    {
        up_id = id;
        wait_app = 0U;
        Boot_BinInit();
        up_sta = UP_BIN;
        return;
    }

    if (cmd == CMD_0503)
    {
        if (up_sta != UP_READY)
        {
            Boot_Err(id, CMD_0503);
            return;
        }

        Boot_Ok(id, CMD_0503);
        delay_1ms(5U);
        if (Boot_Install())
            NVIC_SystemReset();

        g_boot_param.update_state = BOOT_UPDATE_FAILED;
        g_boot_param.fail_count++;
        Boot_ParamSave(&g_boot_param);
        up_sta = UP_WAIT;
        wait_app = 0U;
        return;
    }

    Boot_Err(id, cmd);
}
~~~

### 为什么 UP_BIN 和 UP_READY 要分开

如果收完最后一帧就自动安装，系统无法让上位机确认：

- 包长度是否正确。
- CRC 是否正确。
- 是否还要重传。
- 是否真的要求安装。

UP_READY 表示“包已经准备好了”，CMD_0503 表示“现在执行安装”。这个两阶段设计可以把接收失败和安装失败分开处理。

---

## 十六、调试、故障注入与实验验收

Bootloader 测试不能只验证一次成功升级。必须主动制造错误。

### 实验 1：向量表判断

读取：

~~~text
BL_APP_START_ADDR
BL_APP_START_ADDR + 4
~~~

分别构造：

- 合法 SRAM 栈顶。
- 0xFFFFFFFF 栈顶。
- 栈顶落在 Flash。
- Reset_Handler Thumb 位为 0。
- Reset_Handler 落在 Bootloader 区。
- Reset_Handler 落在 APP 区。

验收标准：Boot_AppIsValid() 能区分这些情况，不对错误地址跳转。

### 实验 2：正常升级

流程：

1. APP 收到 BW_COMMAND_UPDATE_REQUEST。
2. APP 保存 BOOT_UPDATE_REQUESTED。
3. APP 发送应答并复位。
4. Bootloader 进入 UP_WAIT。
5. 发送 CMD_0502 和固件数据。
6. Bootloader 进入 UP_BIN。
7. 包写入 STAGING，进入 UP_READY。
8. 发送 CMD_0503。
9. Bootloader 备份、擦除、写入和校验。
10. 复位启动新 APP。

验收标准：

- 新 APP 能启动。
- app_size 与实际固件大小一致。
- app_crc32 与重新计算值一致。
- update_count 增加。
- last_error 等于 BOOT_ERROR_NONE。

### 实验 3：坏包拒绝

分别测试：

- 修改魔数。
- 截断包尾。
- 改变固件中间一个字节。
- 超过 BL_STAGING_SIZE。
- 去掉包头。
- app_len 等于 0。

验收标准：

- 进入 BOOT_ERROR_PACKAGE_INVALID 或 BOOT_ERROR_RECEIVE_FAILED。
- 不擦除 APP 运行区。
- 设备可以继续等待或回到旧 APP。

### 实验 4：安装中断

在擦除 APP 区、写入 APP 区和保存参数的不同阶段断电，再次上电。

验收标准：

- Bootloader 能读取参数状态。
- 不把半写入 APP 当成有效 APP。
- 保留 BACKUP 区和失败信息。
- 可以进入回滚路径或安全等待路径。

### 实验 5：手动回滚

发送 BW_COMMAND_ROLLBACK。

验收标准：

- huigun_flag 被写成 BOOT_HUIGUN_REQUEST。
- Bootloader 识别并加载回滚元数据。
- BACKUP CRC 正确。
- APP 恢复后 Boot_AppIsValid() 通过。
- 回滚标志被清除。
- 复位后旧 APP 能运行。

### 常见问题

#### 上电后无法进入 APP

读取 APP 向量表两个字，检查栈顶、Thumb 位和复位地址范围。再检查 APP 链接地址是否是 BL_APP_START_ADDR。

#### 升级命令没有进入 Bootloader

检查 APP 是否保存 BOOT_UPDATE_REQUESTED，Boot_ParamSave() 是否成功，复位前 RS485 应答是否完成。

#### 收到数据但无法进入 UP_READY

检查 RS485_Len、RS485_Flag、BIN_START_MS、BIN_END_MS、BIN_BUF_SIZE 和魔数。

#### 安装后 APP 启动失败

检查是否跳过 4 字节包头、APP 大小是否超过 BL_APP_SIZE、写后 CRC 和 Boot_AppIsValid() 是否通过。

#### 掉电后参数状态混乱

检查 param_crc32、参数页缓存、BOOT_UPDATE_INSTALLING 和 last_error。参数页写入必须包含完整擦除和写回流程。

#### 回滚后仍然无法启动

检查 BootRollbackMeta_t 的 magic、size、crc32、meta_crc32，以及 BACKUP 区写入后的 CRC。

### 自测题

#### 题目一

为什么 APP 不能直接跳转到 Bootloader 的安装函数？

答案：APP 可能正在通信、写卡或保存参数，直接跳转会遗留外设和中断状态。APP 应先保存升级请求，再通过复位让 Bootloader 在干净的启动环境中接管。

#### 题目二

为什么升级前要先备份当前 APP？

答案：如果擦除或写入新 APP 时断电，BACKUP 区可以恢复升级前的有效版本，避免设备完全失去可启动程序。

#### 题目三

为什么向量表合法不等于固件完整？

答案：向量表只检查栈顶和复位入口，固件中间内容仍可能损坏，还要检查长度、CRC32 和写后校验。

#### 题目四

为什么 UP_READY 不直接安装？

答案：UP_READY 表示接收阶段完成，安装应该由明确的 CMD_0503 触发，让上位机有机会确认包状态和决定是否执行。

---

## 课程小结

Bootloader 的完整链路可以压缩成：

~~~text
APP 收到升级命令
    → 保存 BOOT_UPDATE_REQUESTED
    → 应答发送完成
    → 系统复位
    → Boot_Task()
    → Boot_AppIsValid() 或进入 UP_WAIT
    → Send_Ask()
    → CMD_0502
    → UP_BIN
    → rx_buf / pkg_buf
    → 魔数、长度、CRC
    → STAGING
    → UP_READY
    → CMD_0503
    → 备份当前 APP
    → BOOT_UPDATE_INSTALLING
    → 擦除 APP
    → 写入新 APP
    → 写后 CRC 和向量表校验
    → BOOT_UPDATE_IDLE
    → NVIC_SystemReset()
    → 新 APP 启动
~~~

失败时的核心原则：

1. 不跳转未知向量。
2. 不把未完成接收的包标记为 READY。
3. 不在包未验证前擦除 APP。
4. 不在未备份旧 APP 前安装新 APP。
5. 不在写后未校验时清除失败状态。
6. 不在回滚元数据无效时盲目复制 BACKUP。
7. 所有失败都写入 last_error 和 fail_count。
8. 使用 RS485_Printf()、OLED 或 LED 让维护人员看到停在哪一步。

至此，四课系统工程扩展形成完整链路：

~~~text
RTC：提供统一时间
  → SD/FATFS：保存配置和日志
  → 低功耗：管理睡眠、唤醒和系统恢复
  → Bootloader：管理固件生命周期和失败回滚
~~~

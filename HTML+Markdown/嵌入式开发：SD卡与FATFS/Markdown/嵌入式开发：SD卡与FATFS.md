# 嵌入式开发：SD 卡与 FATFS 文件系统

## 课程定位

本课是继 RTC 之后的第二课系统工程扩展，依据 081501 工程中的以下内容重新组织：

- 081501/APP/Driver/TF/TF.h
- 081501/APP/Driver/TF/TF.c
- 081501/APP/Driver/TF/sdcard.c
- 081501/APP/Function/APP_TF.h
- 081501/APP/Function/APP_TF.c
- 081501/APP/Library/Third_Party/fat_fs/inc/ff.h
- 081501/APP/Library/Third_Party/fat_fs/src/ff.c

本课保留工程中的主要定义名称，包括 TF_SD_BLOCK_SIZE、TF_Error_t、TF_Init、SD_Read、SD_Write、disk_initialize、disk_read、disk_write、disk_ioctl、get_fattime、TF_ManagedInit、TF_FileReadAll、TF_FileWriteAll、APP_TF_Init、APP_TF_Write、APP_TF_MakeFileName、APP_TF_MakeFolderName、TF_Save3、APP_TF_RecordTask、APP_TF_StoreMake、APP_TF_StoreAppend、APP_TF_StoreHex 和 RS485_Printf 等。

代码按照“硬件接口—块读写—磁盘适配—文件系统—应用层”的顺序重新编写，目的是帮助完全没有文件系统经验的同学理解每一层为什么存在、每一层输入输出什么，以及当文件无法创建时应该从哪一层开始检查。本课不直接复制原工程文件，也不改变原工程的定义名称。

## 学习目标

完成本课后，应当能够：

1. 说清楚 SDIO、SD 卡驱动、diskio、FatFs 和应用层之间的关系。
2. 理解 SD 卡底层为什么以块或扇区为单位进行读写。
3. 根据字节地址计算扇区号、扇区内偏移和本次可处理长度。
4. 理解 SD_Read() 为什么可以跨扇区读取，SD_Write() 为什么需要读改写。
5. 解释 disk_initialize、disk_status、disk_read、disk_write 和 disk_ioctl 各自承担的职责。
6. 理解逻辑盘符 0:/ 与真实 SD 卡硬件地址之间的区别。
7. 使用 f_mount、f_open、f_read、f_write、f_sync、f_close 和 f_opendir 完成基础文件操作。
8. 理解 FA_CREATE_ALWAYS、追加写和覆盖写之间的风险。
9. 使用 TF_ManagedInit() 完成 SD 卡初始化、逻辑盘挂载和根目录检查。
10. 使用 APP_TF_Init() 把存储驱动状态转换成业务层状态。
11. 解释 APP_TF_MakeFileName()、APP_TF_MakeFolderName() 如何结合 RTC 组织文件。
12. 使用 TF_Save3() 保存多通道采样数据，使用 APP_TF_RecordTask() 按周期运行记录任务。
13. 使用 APP_TF_StoreMake()、APP_TF_StoreAppend() 和 APP_TF_StoreHex() 在 RAM 中组装记录。
14. 使用 TF_Error_t 和 TF_ErrorText() 区分未就绪、数据错误、名称错误、空间不足和缓冲区溢出。
15. 能够使用 RS485_Printf() 输出初始化状态和写卡错误，并建立可观察的排错路径。
16. 能够完成从 ADC 数据到 SD 卡日志文件的完整闭环。

---

## 从零理解：SD 卡像仓库，FATFS 像仓库管理员

初学者第一次接触 SD 卡时，常常会产生一个直观但不准确的想法：既然 SD 卡可以插到电脑里看到文件夹，那么单片机只要把一个字符串交给 SD 卡，就应该可以生成一个文件。实际上，SD 卡硬件本身并不理解文件名、目录、扩展名和“追加一行”这些概念。

可以把 SD 卡想成一座只有编号货架的仓库。每个货架有一个固定编号，底层驱动只能提出这样的请求：

- 把第 31 号货架的 512 字节取出来。
- 把一整块 512 字节放回第 50 号货架。
- 查询仓库一共有多少个货架。
- 查询当前仓库是否准备好接受搬运。

SD 卡硬件并不知道 DATA.TXT 是什么，也不知道“这个文件已经写到第 1632 个字节”。这些信息由文件系统维护。FatFs 就像仓库管理员，它保存目录、文件大小、文件起始簇、文件当前偏移以及哪些簇已经被使用。应用层只需要说“打开 0:/DATA.TXT 并写入一行”，FatFs 会把这句话拆成多个底层动作。

### 三种语言之间的翻译

SDIO 外设使用的是硬件语言：时钟、命令、响应、数据线和传输状态。

SD 卡驱动使用的是块传输语言：初始化卡、读取某个物理块、写入某个物理块。

diskio 适配层使用的是文件系统规定的磁盘语言：初始化磁盘、读取逻辑扇区、写入逻辑扇区、查询扇区数量和扇区大小。

FatFs 使用的是文件语言：挂载卷、打开文件、读取文件、写入文件、同步文件、关闭文件、遍历目录。

应用层使用的是业务语言：保存设备 ID、写入配置、保存三通道电压和电流、按日期创建文件、记录写入错误。

数据流可以画成下面这样：

~~~text
ADC 或业务数据
        ↓
APP_TF_StoreMake()
        ↓
APP_TF_Write()
        ↓
TF_ManagedWrite()
        ↓
f_write()
        ↓
disk_write()
        ↓
sd_block_write()
        ↓
SD 卡中的物理扇区
~~~

### 为什么不能直接把文件名交给 SDIO

文件名会被保存在 FAT 文件系统的目录项中。文件内容则会被分配到一个或多个簇中。一个文件可以占用很多扇区，而且这些扇区在物理上不一定连续。

当应用调用 f_open("0:/LOG.TXT", ...) 时，FatFs 可能需要完成以下工作：

1. 解析逻辑盘符 0:/。
2. 读取根目录或目标目录的目录项。
3. 查找 LOG.TXT 是否存在。
4. 根据访问标志决定是打开、创建、覆盖还是追加。
5. 找到文件的起始簇和当前文件大小。
6. 在 f_read() 或 f_write() 时把文件偏移转换为 FAT 簇和逻辑扇区。
7. 调用 disk_read() 或 disk_write() 请求底层读写。

所以，文件 API 和 SDIO API 中间必须有 FatFs 和 diskio 两层，不能把它们混为一个驱动。

### 为什么本课同时讲原始读写和文件读写

SD_Read() 和 SD_Write() 可以帮助我们理解最底层的地址、扇区、偏移和读改写。如果只学习 f_write()，一旦出现挂载失败、数据损坏或跨边界错误，就很难知道问题到底出在文件系统还是 SDIO。

FatFs 则解决了实际工程中的文件管理问题。配置文件、日志文件、目录、文件名和记录追加都不应该由应用层手工计算物理扇区。真正可靠的工程需要把两者分开：

- 需要理解存储介质时，学习 SD_Read()、SD_Write() 和 diskio。
- 需要保存文件时，使用 FatFs 和 TF 文件引擎。
- 需要组织业务数据时，使用 APP_TF.c 的应用层接口。

### 一个重要的可靠性认识

f_write() 返回 FR_OK，只能说明这次 API 调用没有报告文件系统错误。应用还要检查实际写入字节数，并根据可靠性要求调用 f_sync() 或 f_close()。如果数据仍停留在文件系统缓存中，此时突然掉电，文件内容仍可能不完整。

因此，应用层必须明确“保存成功”的含义：

- 是数据已经复制到 RAM 缓冲区？
- 是 FatFs 已经接受了写入请求？
- 是文件已经同步到 SD 卡控制器？
- 是文件已经关闭并完成目录项更新？

不同设备对可靠性的要求不同，但判断标准必须写清楚。

---

## 一、五层结构：从引脚一直追到日志文件

当前工程的 SD/FATFS 路径可以拆为五层。每一层只负责自己的问题，并通过接口把结果交给上一层。

### 第 1 层：GD32 SDIO 外设

这一层直接接触 GD32 的时钟、GPIO、SDIO 控制器和传输状态。它关心：

- SDIO 时钟是否开启。
- SD 卡 GPIO 是否配置成正确复用功能。
- CMD、CLK、D0-D3 是否连接正确。
- 卡是否上电并完成识别。
- 总线宽度是一位还是四位。
- 当前使用轮询、中断还是 DMA。
- 命令是否超时，数据是否出现 CRC 错误。

### 第 2 层：SD 卡驱动

这一层的典型文件是 sdcard.c。它把 SDIO 寄存器操作封装成更容易理解的函数，例如：

- sd_init()
- sd_power_on()
- sd_card_init()
- sd_card_information_get()
- sd_card_select_deselect()
- sd_cardstatus_get()
- sd_block_read()
- sd_block_write()

应用不应该直接在 APP_TF.c 中操作 SDIO 寄存器。否则应用层会同时承担文件命名、业务记录、时序等待和硬件错误处理，代码会迅速失去边界。

### 第 3 层：diskio 适配层

FatFs 只规定磁盘接口，不知道具体芯片型号。diskio 适配层把 FatFs 的请求翻译成当前工程的 SD 卡驱动函数：

- disk_initialize()
- disk_status()
- disk_read()
- disk_write()
- disk_ioctl()
- get_fattime()

这一层是移植 FatFs 的关键。如果 SDIO 驱动已经能读写，但 disk_read() 的扇区编号、返回值或缓冲区长度处理错误，FatFs 仍然无法正常工作。

### 第 4 层：FatFs 文件系统

FatFs 负责：

- 挂载文件系统。
- 解析逻辑盘符。
- 查找目录项。
- 创建和删除文件。
- 分配和回收簇。
- 维护文件大小和当前偏移。
- 处理目录和文件属性。
- 组织对 diskio 的多次读写。

本工程使用的函数包括 f_mount()、f_open()、f_read()、f_write()、f_sync()、f_close()、f_opendir()、f_readdir() 和 f_stat()。

### 第 5 层：应用层

APP_TF.c 决定：

- 初始化后是否进入记录状态。
- 配置文件和日志文件叫什么名字。
- 文件夹按固定名称、日期、时间、序号还是设备 ID 创建。
- 一条记录包含哪些数据。
- 每隔多长时间记录一次。
- 文件达到多少条记录后轮换。
- 写卡失败后是重试、停止还是等待人工处理。
- 如何使用 RS485_Printf() 告知上位机。

### 完整数据流

~~~text
ADC_PC0_Task() / ADC_PC1_Task()
            ↓
      bw_channel_data.channel[]
            ↓
      TF_Save3(ch0, ch1, ch2)
            ↓
      APP_TF_StoreMake("%.3f|%.3f|%.3f")
            ↓
      APP_TF_Write(...)
            ↓
      TF_ManagedWrite(...)
            ↓
      f_write()
            ↓
      disk_write()
            ↓
      sd_block_write()
            ↓
          SD 卡文件
~~~

阅读一个存储函数时，应当继续追问三个问题：

1. 它最终会调用哪个 diskio 函数？
2. 一次请求对应多少个 512 字节扇区？
3. 调用者是否检查了实际长度、同步结果和错误码？

---

## 二、GD32 SDIO 初始化：先让卡听懂主机命令

SD 卡初始化不是“打开一个 GPIO”这么简单。主机和 SD 卡需要先完成一系列协商，才能知道卡是否存在、卡支持多大容量、当前应该使用什么总线宽度。

典型初始化路径如下：

~~~text
开启 RCU 时钟
        ↓
配置 SDIO GPIO
        ↓
关闭并复位 SDIO
        ↓
SD 卡上电
        ↓
卡复位并进入识别状态
        ↓
读取 CID/CSD 等信息
        ↓
选择卡 RCA
        ↓
读取卡状态
        ↓
切换到 4-bit 总线
        ↓
选择轮询或 DMA 传输模式
~~~

### sd_init() 的教学重写

~~~c
sd_error_enum sd_init(void)
{
    sd_error_enum status;

    /* 1. 配置 SDIO 相关时钟、GPIO 和传输环境 */
    rcu_config();
    gpio_config();
    sdio_deinit();

    /* 2. 让 SD 卡上电并进入可识别状态 */
    status = sd_power_on();
    if (status != SD_OK)
        return status;

    /* 3. 获取卡的 CID、CSD 和容量能力 */
    status = sd_card_init();
    if (status != SD_OK)
        return status;

    /* 4. 先使用初始一位总线完成稳定识别 */
    sdio_clock_config(SDIO_SDIOCLKEDGE_RISING,
                      SDIO_CLOCKBYPASS_DISABLE,
                      SDIO_CLOCKPWRSAVE_DISABLE,
                      SD_CLK_DIV_TRANS);
    sdio_bus_mode_set(SDIO_BUSMODE_1BIT);
    sdio_hardware_clock_disable();

    return SD_OK;
}
~~~

这里的函数名和具体枚举名称需要以芯片库版本为准，但初始化思想是一致的：先完成卡识别，再进行正常传输配置。刚接触 SDIO 时，不要把“卡识别”和“文件挂载”看成一个动作。

### TF_Init() 的驱动边界

TF_Init() 位于 sdcard.c 和 FatFs 之间。它不负责创建业务文件，但需要确认物理卡已经可以被文件系统使用。

~~~c
uint8_t TF_Init(void)
{
    sd_error_enum status;
    sd_card_info_struct card_info;
    uint32_t card_status;

    s_sd_initialized = 0U;
    s_card_sector_count = 0UL;
    s_last_error = TF_ERROR_NOT_READY;

    status = sd_init();

    if (status == SD_OK)
        status = sd_card_information_get(&card_info);

    if (status == SD_OK)
        s_card_sector_count =
            card_info.card_capacity / TF_SD_BLOCK_SIZE;

    if (status == SD_OK)
        status = sd_card_select_deselect(card_info.card_rca);

    if (status == SD_OK)
        status = sd_cardstatus_get(&card_status);

    if (status != SD_OK)
        return 0U;

    if (sd_bus_mode_config(SDIO_BUSMODE_4BIT) != SD_OK)
        return 0U;

    if (sd_transfer_mode_config(SD_POLLING_MODE) != SD_OK)
        return 0U;

    s_sd_initialized = 1U;
    s_last_error = TF_OK;
    return 1U;
}
~~~

### 为什么要除以 TF_SD_BLOCK_SIZE

card_capacity 表示的是容量大小，TF_SD_BLOCK_SIZE 表示一个块的字节数。二者相除才能得到逻辑扇区数量：

~~~text
扇区数量 = 总容量（字节）÷ 每扇区字节数
         = card_capacity ÷ 512
~~~

FatFs 需要通过 disk_ioctl() 查询这个扇区数量，才能判断文件系统的边界。扇区数量错误可能造成以下问题：

- 挂载失败。
- 文件创建后很快报告空间不足。
- 文件系统认为某些区域不存在。
- 读写越界，造成数据损坏。

### 硬件排查优先级

如果 sd_init() 都没有成功，应按照下面顺序检查：

1. SD 卡供电是否稳定，电压是否符合卡座和芯片要求。
2. CMD、CLK、D0-D3 是否接到了正确的复用引脚。
3. CMD 和数据线是否需要上拉。
4. 主控和 SD 卡之间的电平是否匹配。
5. SDIO 时钟分频是否过快。
6. 卡座接触是否可靠。
7. 是否在卡已经上电稳定后才发送识别命令。

不要在 sd_init() 失败时先修改 f_open() 的路径，因为此时文件系统还没有机会运行。

---

## 三、512 字节扇区：理解地址、偏移和读改写

本工程定义：

~~~c
#define TF_SD_BLOCK_SIZE 512UL
~~~

这个宏是整个存储路径的重要边界。SD_Read() 和 SD_Write() 接收的是字节地址，但底层 sd_block_read() 和 sd_block_write() 通常按扇区编号和完整块进行传输。因此必须把字节地址拆开。

### 字节地址换算

~~~text
sector = address ÷ 512
offset = address mod 512
chunk  = 512 - offset
~~~

如果 address 是 1027：

~~~text
sector = 1027 ÷ 512 = 2
offset = 1027 mod 512 = 3
~~~

这表示目标数据在第 2 个扇区的第 3 个字节处。本次最多可以处理 509 个字节，之后就到达下一个扇区。

### SD_Read() 的跨扇区读取

~~~c
uint8_t SD_Read(uint32_t address,
                uint8_t *data,
                uint32_t size)
{
    uint32_t sector;
    uint32_t offset;
    uint32_t chunk;

    if ((data == NULL) && (size != 0UL))
        return 0U;

    if (tf_ensure_initialized() == 0U)
        return 0U;

    while (size != 0UL)
    {
        sector = address / TF_SD_BLOCK_SIZE;
        offset = address % TF_SD_BLOCK_SIZE;
        chunk = TF_SD_BLOCK_SIZE - offset;

        if (chunk > size)
            chunk = size;

        if (tf_read_sector(sector, s_sector_buffer) == 0U)
            return 0U;

        memcpy(data, &s_sector_buffer[offset], chunk);

        address += chunk;
        data += chunk;
        size -= chunk;
    }

    return 1U;
}
~~~

这段代码的关键不是 memcpy()，而是循环中的三个变化：

- address 每次增加当前已经读取的字节数。
- data 每次移动到目标缓冲区的下一个位置。
- size 每次减少已经完成的字节数。

当一次读取跨过 512 字节边界时，while 循环会自动进入下一个扇区。

### SD_Write() 的读改写

写入和读取不同。读取可以只取目标范围；写入小片段时，需要保护同一扇区中没有被修改的字节。

~~~c
uint8_t SD_Write(uint32_t address,
                 const uint8_t *data,
                 uint32_t size)
{
    uint32_t sector;
    uint32_t offset;
    uint32_t chunk;

    if ((data == NULL) && (size != 0UL))
        return 0U;

    if (tf_ensure_initialized() == 0U)
        return 0U;

    while (size != 0UL)
    {
        sector = address / TF_SD_BLOCK_SIZE;
        offset = address % TF_SD_BLOCK_SIZE;
        chunk = TF_SD_BLOCK_SIZE - offset;

        if (chunk > size)
            chunk = size;

        /* 先保留目标范围之外的原有数据 */
        if (tf_read_sector(sector, s_sector_buffer) == 0U)
            return 0U;

        memcpy(&s_sector_buffer[offset], data, chunk);

        /* 修改后写回完整扇区 */
        if (tf_write_sector(sector, s_sector_buffer) == 0U)
            return 0U;

        address += chunk;
        data += chunk;
        size -= chunk;
    }

    return 1U;
}
~~~

### 为什么必须先读整个扇区

假设第 2 个扇区已经有 512 个字节，其中前 100 个字节是设备配置，后 412 个字节是历史记录。现在应用只想修改第 20 到第 30 个字节。

如果驱动直接构造一个只有 11 个字节的新块写入扇区，就可能把剩余 501 个字节变成无效数据。正确做法是：

1. 读出完整的 512 字节。
2. 只修改第 20 到第 30 个字节。
3. 把剩余字节原样保留。
4. 把完整的 512 字节写回。

这就是读改写。它是对底层块设备进行小范围更新时必须掌握的基本模式。

### 一个简单的边界实验

可以准备一个 1024 字节的测试区域：

1. 先把第一个扇区填入 0x11。
2. 把第二个扇区填入 0x22。
3. 从地址 500 开始写入 40 个字节。
4. 再读取地址 0 到 1023。
5. 检查地址 500 到 539 被修改。
6. 检查地址 0 到 499 和 540 到 1023 没有被破坏。

这个实验能够直接证明跨扇区读改写是否正确。

---

## 四、diskio：把 FatFs 接到 SDIO

FatFs 是通用文件系统组件，不能知道当前使用的是 GD32 哪一个 SDIO 控制器。因此它只提出一组标准接口，实际工程负责完成适配。

### diskio 主要接口

| 函数 | 作用 | 单位 |
|---|---|---|
| disk_initialize() | 初始化逻辑磁盘 | 逻辑盘号 |
| disk_status() | 查询逻辑磁盘状态 | 逻辑盘号 |
| disk_read() | 从逻辑扇区读取 | 扇区号、扇区数 |
| disk_write() | 写入逻辑扇区 | 扇区号、扇区数 |
| disk_ioctl() | 查询容量、扇区大小等控制信息 | 控制命令 |
| get_fattime() | 提供 FAT 目录时间 | 压缩位域时间 |

### disk_read() 的接口模型

~~~c
DRESULT disk_read(BYTE drive,
                  BYTE *buffer,
                  DWORD sector,
                  BYTE count)
{
    BYTE index;

    if ((drive != 0U) ||
        (buffer == NULL) ||
        (count == 0U))
        return RES_PARERR;

    if (tf_ensure_initialized() == 0U)
        return RES_NOTRDY;

    for (index = 0U; index < count; index++)
    {
        if (tf_read_sector((uint32_t)sector + index,
                           &buffer[(uint32_t)index * 512U]) == 0U)
            return RES_ERROR;
    }

    return RES_OK;
}
~~~

这里需要注意：

- drive 是逻辑盘号，本工程只使用 0。
- sector 是逻辑扇区号，不是字节地址。
- count 是连续扇区数量。
- buffer 至少要能够容纳 count 乘以 512 字节。
- 任何一个扇区读取失败，都必须返回错误。

### disk_write() 的对称关系

disk_write() 的输入与 disk_read() 类似，只是 buffer 变成待写入的数据。它不能只返回“函数执行到了末尾”，必须将底层错误转换为 FatFs 认识的 DRESULT。

~~~c
DRESULT disk_write(BYTE drive,
                   const BYTE *buffer,
                   DWORD sector,
                   BYTE count)
{
    BYTE index;

    if ((drive != 0U) ||
        (buffer == NULL) ||
        (count == 0U))
        return RES_PARERR;

    if (tf_ensure_initialized() == 0U)
        return RES_NOTRDY;

    for (index = 0U; index < count; index++)
    {
        if (tf_write_sector((uint32_t)sector + index,
                            &buffer[(uint32_t)index * 512U]) == 0U)
            return RES_ERROR;
    }

    return RES_OK;
}
~~~

### 逻辑盘符 0:/

在 FatFs 中：

~~~text
0:/Config.ini
0:/LOG/20260818/DATA.TXT
~~~

这里的 0: 是逻辑盘符，不是 Windows 的磁盘编号，也不是 SD 卡的物理扇区地址。FatFs 看到 0:/ 后，会把请求交给 drive 等于 0 的 diskio 接口。

如果应用把 0:/ 写成一个未实现的盘符，例如 1:/，可能会得到无效驱动器或未就绪错误。因此路径格式和逻辑盘配置必须统一。

### disk_ioctl() 为什么重要

FatFs 需要知道：

- 当前逻辑盘总共有多少个扇区。
- 每个扇区有多少字节。
- 擦除块的大小是多少。
- 是否需要同步底层设备。

disk_ioctl() 如果返回错误的容量或扇区大小，文件系统的簇计算就会出错。很多“能初始化但写几次就满”“文件大小异常”的问题，最终都与 disk_ioctl() 的信息不一致有关。

### get_fattime() 的时间压缩

RTC 保存的是分开的年月日时分秒，而 FAT 目录项使用压缩后的位域。教学模型如下：

~~~c
DWORD get_fattime(void)
{
    uint16_t year = s_fat_time_hint.year;

    if (year < 1980U)
        year = 1980U;

    if (year > 2107U)
        year = 2107U;

    return ((DWORD)(year - 1980U) << 25)
         | ((DWORD)(s_fat_time_hint.month & 0x0FU) << 21)
         | ((DWORD)(s_fat_time_hint.day & 0x1FU) << 16)
         | ((DWORD)(s_fat_time_hint.hour & 0x1FU) << 11)
         | ((DWORD)(s_fat_time_hint.minute & 0x3FU) << 5)
         | ((DWORD)(s_fat_time_hint.second / 2U) & 0x1FU);
}
~~~

这里有两个容易混淆的时间：

1. get_fattime() 提供文件属性中的创建或修改时间。
2. 日志字符串中的时间是应用自己写入文件内容的字段。

即使 FAT 目录时间正确，日志内容仍可能因为 RTC 未校时而错误；反过来，即使日志内容带有正确时间，电脑查看文件属性时也可能看到默认时间。两者要分别验证。

---

## 五、挂载文件系统与使用 FatFs API

SDIO 可以读写物理扇区后，FatFs 仍然需要知道这些扇区属于什么文件系统。f_mount() 就是把一个 FATFS 工作对象绑定到逻辑盘。

### TF_ManagedInit() 的职责

TF_ManagedInit() 位于底层 TF 驱动和应用层之间，主要完成：

1. 关闭可能残留的文件对象。
2. 清除文件引擎状态。
3. 调用 TF_Init() 初始化 SD 卡。
4. 调用 f_mount() 挂载逻辑盘。
5. 调用 f_opendir() 检查根目录。
6. 设置 managed ready 标志。
7. 将 FatFs 错误转换为 TF_Error_t。

~~~c
uint8_t TF_ManagedInit(void)
{
    FRESULT result;

    TF_FileEngineCloseAll();
    memset(s_managed_targets, 0,
           sizeof(s_managed_targets));
    s_managed_ready = 0U;

    if (TF_Init() == 0U)
        return 0U;

    result = f_mount(0U, &s_file_system);
    if (result != FR_OK)
    {
        tf_set_fs_error(result);
        return 0U;
    }

    result = f_opendir(&root, "0:/");
    if (result != FR_OK)
    {
        f_mount(0U, NULL);
        tf_set_fs_error(result);
        return 0U;
    }

    s_managed_ready = 1U;
    return 1U;
}
~~~

### 常用 FatFs 函数

#### f_mount()

建立逻辑盘和 FATFS 工作对象之间的关系。挂载失败时，后续 f_open() 的失败往往只是结果，而不是根本原因。

#### f_open()

打开已有文件、创建新文件或覆盖文件。访问标志会决定文件是否被截断、是否允许写入以及文件不存在时是否创建。

#### f_read()

从当前文件偏移处读取数据。除了 FRESULT，还要检查实际读取字节数。

#### f_write()

将数据写入当前文件偏移处。除了 FRESULT，还要检查实际写入字节数。

#### f_sync()

把文件对象的缓存和目录信息同步到介质。对重要日志，可以按照批量策略或时间策略调用。

#### f_close()

关闭文件对象并完成必要的目录项更新。文件关闭后，文件对象才可以安全地复用。

#### f_opendir() 和 f_readdir()

打开目录并逐项读取目录内容。文件命名轮换、判断文件是否存在和统计目录数量时会用到。

#### f_stat()

查询某个文件或目录是否存在、文件大小和属性。

### TF_FileWriteAll() 的完整读写模型

适合写入固定路径的配置文件时，可以使用一次性打开、写入、同步、关闭的模式：

~~~c
uint8_t TF_FileWriteAll(const char *path,
                        const void *data,
                        uint16_t size)
{
    FIL file;
    FRESULT result;
    UINT written = 0U;

    if ((path == NULL) ||
        ((data == NULL) && (size != 0U)))
        return 0U;

    result = f_open(&file,
                    path,
                    FA_CREATE_ALWAYS | FA_WRITE);
    if (result != FR_OK)
        return 0U;

    result = f_write(&file,
                     data,
                     size,
                     &written);

    if ((result != FR_OK) ||
        (written != size))
    {
        f_close(&file);
        return 0U;
    }

    if (f_sync(&file) != FR_OK)
    {
        f_close(&file);
        return 0U;
    }

    return (f_close(&file) == FR_OK) ? 1U : 0U;
}
~~~

### 访问标志的风险

FA_CREATE_ALWAYS | FA_WRITE 会把已有文件截断后重新写入。如果把它错误地用于日志追加，每次写入都会清空旧内容。

应用需要区分：

- 覆盖写：配置文件、一次性导出文件。
- 追加写：日志文件、历史记录。
- 新建写：只允许文件不存在时创建。
- 更新写：修改已有配置中的某个键。

访问标志不是形式上的参数，而是数据保留策略的一部分。

---

## 六、APP_TF_Init()：把存储能力交给应用层

底层驱动解决的是“卡能不能读写”和“文件系统能不能访问”。应用层还要规定初始化后做什么。APP_TF_Init() 是业务层的入口。

### APP_TF_Init() 的教学模型

~~~c
APP_TF_Result_t APP_TF_Init(void)
{
    APP_TF_Result_t result;
    uint16_t device_id;

    APP_TF_Ready = 0U;
    APP_TF_Recording = 0U;

    /* 初始化 SDIO、SD 卡并挂载 FatFs */
    if (TF_ManagedInit() == 0U)
    {
        result = TF_GetLastError();

        if (result == APP_TF_OK)
            result = APP_TF_ERROR_STORAGE;

        TF_Init_Result(result);
        return result;
    }

    /* 创建默认文件或目录 */
    result = APP_TF_CreateDefaultFiles();
    if (result != APP_TF_OK)
        return result;

    /* 设备 ID 可以来自 SD 文件、Flash 或业务配置 */
    device_id = ID_Read_SD();
    if (device_id != TF_ID_INVALID)
        APP_TF_NameContext.device_id = device_id;

    APP_TF_Ready = 1U;
    APP_TF_Recording = 1U;

    /* 把当前参数写成可以人工查看的配置文件 */
    APP_TF_SaveConfig();

    TF_Init_Result(APP_TF_OK);
    return APP_TF_OK;
}
~~~

### 初始化状态应该如何理解

#### 未就绪

APP_TF_Ready 等于 0，表示应用不能认为存储可用。所有周期写入任务都应该立即返回，避免系统不断访问失败的设备。

#### 存储就绪

TF_ManagedInit() 成功，说明 SD 卡初始化成功、逻辑盘挂载成功、根目录可以访问。此时应用才可以创建目录和文件。

#### 恢复业务

从 SPI Flash 恢复的变比、阈值、设备 ID 等参数，可以被格式化并写入 Config.ini。这样 SD 卡中的配置能反映当前业务状态。

#### 向外报告

TF_Init_Result() 使用 RS485_Printf() 输出 TF OK 或具体错误名称。调试时，不应只点亮一个“故障灯”，还要给出可以定位层级的文字。

### 为什么需要独立的 APP_TF_Result_t

FatFs 的 FRESULT 适合文件系统内部，但应用层还需要表达：

- 存储未就绪。
- 文件名生成失败。
- 记录缓冲区溢出。
- 达到文件数量限制。
- 配置内容格式错误。
- 设备 ID 不存在。

因此，TF_Error_t 和 APP_TF_Result_t 可以分别承担底层错误和应用错误，再通过 TF_ErrorText() 统一输出。

---

## 七、文件夹与文件命名：让数据可以被找到

如果所有记录都写入同一个固定文件，文件会越来越大，掉电恢复和人工查找都会变得困难。合理的命名规则能够把时间、设备、通道和序号变成文件组织结构。

### 命名上下文

APP_TF_NameContext 中可以保存：

- RTC 当前年月日时分秒。
- 设备 ID。
- 文件序号。
- 文件夹序号。
- 当前文件记录数量。
- 自定义名称或项目编号。

APP_TF_Write() 在生成文件名前，需要先读取 RTC 并更新这个上下文。

### APP_TF_MakeFileName() 的教学模型

~~~c
static uint8_t APP_TF_MakeFileName(uint8_t rule,
                                   uint32_t sequence,
                                   char *output,
                                   uint16_t output_size)
{
    TF_Time_t *time = &APP_TF_NameContext.time;
    int length = -1;

    switch (rule)
    {
    case APP_TF_NAME_1_FIXED:
        length = snprintf(output,
                          output_size,
                          "DATA.TXT");
        break;

    case APP_TF_NAME_2_DATE:
        length = snprintf(output,
                          output_size,
                          "DATA%04u%02u%02u.TXT",
                          time->year,
                          time->month,
                          time->day);
        break;

    case APP_TF_NAME_3_DATETIME:
        length = snprintf(output,
                          output_size,
                          "DATA%04u%02u%02u%02u%02u%02u.TXT",
                          time->year,
                          time->month,
                          time->day,
                          time->hour,
                          time->minute,
                          time->second);
        break;

    case APP_TF_NAME_4_SEQUENCE:
        length = snprintf(output,
                          output_size,
                          "DATA%04lu.TXT",
                          (unsigned long)sequence);
        break;

    default:
        break;
    }

    return (uint8_t)((length >= 0) &&
                     ((uint32_t)length < output_size));
}
~~~

### APP_TF_MakeFolderName()

文件夹可以采用类似策略：

- 固定：0:/DATA
- 日期：0:/20260818
- 日期加设备：0:/DEV1001/20260818
- 序号：0:/RUN0003
- 自定义：由上位机命令或配置文件给出

文件夹名和文件名都必须检查长度，不能只依赖 snprintf() 不崩溃。snprintf() 返回的是“理论上需要的字符数”，如果这个数大于等于 output_size，说明输出被截断，必须返回名称或溢出错误。

### 与 RTC 的关系

RTC 提供“现在是什么时间”，SD/FATFS 应用决定“用这个时间怎样组织文件”。

如果 RTC 尚未校时：

- 日期文件夹可能被创建为默认年份。
- 日志记录时间可能不可信。
- 同一批文件可能被写到错误日期。
- 上位机无法根据文件名正确排序。

因此，SD 初始化顺序通常应放在 RTC 初始化之后，或者明确保存一个“RTC 尚未校时”状态，禁止在时间不可信时使用日期命名。

---

## 八、三通道采样日志：把 ADC、RTC、SysTick 和 SD 连接起来

当前工程示例是把三路业务数据格式化成一行文本：

~~~text
ch0|ch1|ch2
12.345|2.100|0.842
12.301|2.098|0.846
~~~

文本格式适合调试和电脑查看，但会占用更多空间。初学阶段先使用文本，是为了让同学能够直接打开 SD 卡检查结果，确认“代码保存的内容”和“设备测量的内容”一致。

### APP_TF_StoreMake()

APP_TF_StoreMake() 负责把格式化数据放进应用层缓冲区。它的作用类似一个受长度保护的 snprintf()：

~~~c
uint8_t APP_TF_StoreMake(const char *format, ...)
{
    va_list args;
    int length;

    va_start(args, format);
    length = vsnprintf(APP_TF_Store,
                        APP_TF_STORE_SIZE,
                        format,
                        args);
    va_end(args);

    if ((length < 0) ||
        ((uint32_t)length >= APP_TF_STORE_SIZE))
        return 0U;

    APP_TF_StoreLength = (uint16_t)length;
    return 1U;
}
~~~

### 为什么不能忽略缓冲区长度

APP_TF_STORE_SIZE 在工程中定义为 512。虽然一条三通道记录可能只有几十个字节，但如果未来加入时间、设备 ID、报警状态和更多通道，长度就可能增长。

一旦格式化输出超过缓冲区：

- 旧式 sprintf() 可能覆盖相邻变量。
- 记录内容可能被截断。
- 文件中出现无法解析的半行。
- 错误可能延迟到很久以后才表现出来。

因此，所有格式化写入都应检查返回长度。

### APP_TF_StoreAppend() 和 APP_TF_StoreHex()

当一条记录由多个字段组成时，可以先使用 APP_TF_StoreMake() 创建开头，再使用 APP_TF_StoreAppend() 继续追加。对于原始数据、通信帧和校准结果，可以使用 APP_TF_StoreHex() 把字节数组转成十六进制字符串。

例如：

~~~text
time=20260818143000,id=1001,data=01 03 00 10
~~~

追加函数必须始终知道：

- 当前已经使用了多少字节。
- 缓冲区还剩多少字节。
- 是否需要添加分隔符。
- 是否需要添加字符串结束符。

### TF_Save3() 的教学重写

~~~c
APP_TF_Result_t TF_Save3(float ch0,
                         float ch1,
                         float ch2)
{
    /* 先在 RAM 中组装一行文本 */
    if (APP_TF_StoreMake("%.3f|%.3f|%.3f",
                         ch0,
                         ch1,
                         ch2) == 0U)
        return APP_TF_ERROR_OVERFLOW;

    /* 使用 RTC 时间生成文件名，每个文件最多 10 条记录 */
    return APP_TF_Write(APP_TF_NAME_1_FIXED,
                        1U,
                        0U,
                        APP_TF_NAME_3_DATETIME,
                        10U,
                        TF_WRITE_APPEND,
                        NULL,
                        "ch0|ch1|ch2");
}
~~~

这里有两个层次：

1. APP_TF_StoreMake() 只负责在 RAM 中准备本次记录。
2. APP_TF_Write() 负责决定路径、文件名、文件夹、写入方式和记录轮换。

把“组装内容”和“写入文件”拆开后，未来可以把同一条记录同时写入 SD 卡、通过 RS485 发送或显示到 OLED，而不需要重新计算业务数据。

---

## 九、APP_TF_RecordTask()：按周期运行，而不是在中断中写文件

文件系统操作可能执行较长时间。它可能需要搜索目录、分配簇、读写多个扇区、同步目录项或等待 SD 卡内部完成擦写。因此不应该在定时器中断或 ADC 中断中直接调用 f_write()。

### APP_TF_RecordTask() 的教学重写

~~~c
void APP_TF_RecordTask(void)
{
    static uint32_t last_write_ms = 0U;
    uint32_t now_ms;
    APP_TF_Result_t result;

    if ((APP_TF_Ready == 0U) ||
        (APP_TF_Recording == 0U))
        return;

    now_ms = get_system_ms();

    if ((uint32_t)(now_ms - last_write_ms) < 1000UL)
        return;

    last_write_ms = now_ms;

    result = TF_Save3(
        bw_channel_data.channel[
            BW_CHANNEL_SAMPLE_VOLTAGE1],
        bw_channel_data.channel[
            BW_CHANNEL_SAMPLE_VOLTAGE2],
        bw_channel_data.channel[
            BW_CHANNEL_CURRENT]);

    if (result != APP_TF_OK)
    {
        RS485_Printf("TF write error:%s\r\n",
                     TF_ErrorText(result));

        APP_TF_Ready = 0U;
        APP_TF_Recording = 0U;
    }
}
~~~

### 为什么使用 SysTick 控制周期

RTC 适合表示年月日时分秒，但不一定适合作为快速任务调度基础。SysTick 或系统毫秒计数适合判断“距离上次执行是否已经过去 1000 ms”。

这里是两个不同的时间职责：

- SysTick：决定任务什么时候运行。
- RTC：决定当前真实日期和时间，参与文件名和日志内容。

### 为什么写卡失败后停止记录

最简单的错误处理不是无限重试。SD 卡可能已经被拔出、文件系统可能已经损坏、电源可能已经不稳定。如果任务每 1 秒无条件重试：

- RS485 会被错误信息刷屏。
- CPU 长时间停在存储访问中。
- 业务层无法知道当前记录已经不可信。
- 可能进一步损坏文件系统。

当前教学模型在失败后清除 APP_TF_Ready 和 APP_TF_Recording，使任务停止继续写卡，再由上层决定是提示用户重新插卡、重新初始化，还是等待下一次维护命令。

### 文件轮换

工程中 APP_TF_READ_MAX_RECORDS 等限制用于控制单个文件中的记录数量。达到限制后，可以：

1. 关闭当前文件。
2. 增加文件或文件夹序号。
3. 根据 RTC 重新生成名称。
4. 创建下一个文件。
5. 写入表头。
6. 继续记录。

文件轮换的好处是单个文件不会无限增长，电脑打开和导出都更方便。

---

## 十、配置文件与 Flash 参数同步

SPI Flash 和 SD 卡适合保存不同类型的数据：

| 存储位置 | 适合保存的内容 | 主要特点 |
|---|---|---|
| SPI Flash | 设备 ID、变比、阈值、校准参数、升级标志 | 断电后快速恢复，容量较小，需要注意擦写寿命 |
| SD 卡 | 配置文本、采样日志、调试记录、导出文件 | 容量大，方便电脑读取和更换 |
| RAM | 当前运行状态、临时记录、格式化缓冲 | 速度快，断电丢失 |

### APP_TF_SaveConfig() 的教学模型

~~~c
APP_TF_Result_t APP_TF_SaveConfig(void)
{
    char config_text[APP_TF_STORE_SIZE];
    int length;

    length = snprintf(
        config_text,
        sizeof(config_text),
        "[info]\r\n"
        "device_id=%u\r\n"
        "ch0_ratio=%.3f\r\n"
        "ch1_ratio=%.3f\r\n"
        "ch2_limit=%.3f\r\n",
        bw_device_id,
        bw_channel_data.ratio[0],
        bw_channel_data.ratio[1],
        bw_channel_data.limit[2]);

    if ((length < 0) ||
        ((uint32_t)length >= sizeof(config_text)))
        return APP_TF_ERROR_OVERFLOW;

    if (TF_FileWriteAll("0:/Config.ini",
                        config_text,
                        (uint16_t)length) == 0U)
        return TF_GetLastError();

    return APP_TF_OK;
}
~~~

配置文件应该在明确的时机保存：

- 上电恢复参数后保存一次。
- 用户通过 RS485 修改参数并确认后保存。
- 校准流程完成后保存。
- 设备执行“保存配置”命令时保存。

不要在每一次采样任务中覆盖 Config.ini，否则会造成不必要的 SD 卡写入，也可能在掉电时留下半个配置文件。

### 读取配置时的边界

TF_FileReadAll() 读取到的字节数不一定包括字符串结束符。因此应用通常需要：

1. 准备一个比目标文件多一个字节的缓冲区。
2. 调用 TF_FileReadAll()。
3. 根据实际读取长度补上字符 0。
4. 检查 section、键名、等号和数值格式。
5. 检查每个参数的上下限。
6. 对缺失项使用明确的默认值。

不能把 SD 卡中的任意文本直接转换成设备参数。文件可能被电脑修改，也可能因为掉电而不完整。

---

## 十一、错误码：建立从故障到代码位置的路径

工程定义 TF_Error_t，用于把底层 SD/FatFs 错误转换为应用层可以识别的类别。错误码不是装饰，它决定了排错方向。

### 常见错误

| 错误码 | 含义 | 首先检查 |
|---|---|---|
| TF_ERROR_NOT_READY | 卡未初始化、未挂载、被拔出或逻辑盘无效 | TF_Init、TF_ManagedInit、f_mount |
| TF_ERROR_DATA | SDIO 数据传输、CRC、超时或磁盘读写失败 | sd_block_read/write、disk_read/write |
| TF_ERROR_NAME | 路径、目录或文件名不合法 | 0:/、名称规则、路径长度 |
| TF_ERROR_FULL | 写保护、空间不足或文件数量达到限制 | disk_ioctl、空间、轮换策略 |
| TF_ERROR_OVERFLOW | 路径、记录或配置超过缓冲区 | APP_TF_STORE_SIZE、路径容量 |
| TF_ERROR_FORMAT | 配置文件或记录格式错误 | 解析过程、分隔符、字段数量 |
| TF_ERROR_VERIFY | 写入后校验不一致 | 读回数据、校验和、掉电保护 |

### TF_Init_Result() 与 RS485_Printf()

~~~c
static void TF_Init_Result(APP_TF_Result_t result)
{
    if (result == APP_TF_OK)
    {
        RS485_Printf("TF OK\r\n");
    }
    else
    {
        RS485_Printf("TF ERROR:%s\r\n",
                     TF_ErrorText(result));
    }
}
~~~

记录任务中的错误输出：

~~~c
if (TF_Save3(ch0, ch1, ch2) != APP_TF_OK)
{
    RS485_Printf("TF write error:%s\r\n",
                 TF_ErrorText(TF_GetLastError()));

    APP_TF_Recording = 0U;
}
~~~

这样，上位机或串口助手可以看到：

~~~text
TF OK
TF ERROR:NOT_READY
TF write error:DATA
TF write error:OVERFLOW
~~~

### 看到不同错误时应该回到哪里

#### TF ERROR:NOT_READY

回到 TF_Init()、TF_ManagedInit()、disk_initialize()、disk_status() 和 f_mount()。先确认卡是否真的初始化并挂载。

#### TF ERROR:NAME

检查路径是否以 0:/ 开始，目录是否存在，名称是否包含 FatFs 不支持的字符，以及路径缓冲区是否溢出。

#### TF ERROR:DATA

检查 SDIO 时序、电源、卡座接触、扇区编号、disk_read() 和 disk_write() 的返回值。

#### TF ERROR:FULL

检查 SD 卡剩余空间、文件数量限制、文件轮换策略和写保护状态。

#### TF ERROR:OVERFLOW

检查 APP_TF_STORE_SIZE、文件名缓冲区、文件夹缓冲区、配置文件缓冲区和记录长度。

---

## 十二、调试与实验验收

SD/FATFS 调试必须从底层到应用层逐层证明。不能只用“文件没有生成”描述所有问题。

### 实验 1：SDIO 与卡状态

调用 TF_Init()，输出卡初始化结果、卡容量、扇区大小和扇区数量。

验收标准：

- 能区分 sd_init() 失败与 f_mount() 失败。
- 能读出 TF_SD_BLOCK_SIZE。
- 能通过 disk_ioctl() 获取扇区数量。
- RS485_Printf() 输出明确的错误名称。

### 实验 2：原始扇区读改写

在已知区域中写入跨 512 字节边界的短数据，再读取相邻区域。

验收标准：

- 目标范围内的数据正确。
- 目标范围之外的数据不被覆盖。
- 地址 0、地址 511、地址 512 和跨边界地址都能测试。

### 实验 3：固定配置文件

使用 TF_FileWriteAll() 创建 0:/Config.ini，再使用 TF_FileReadAll() 读回。

验收标准：

- 文件能创建。
- 实际读取长度正确。
- 应用补充了字符串结束符。
- 内容和原始配置一致。
- 第二次覆盖写的行为符合预期。

### 实验 4：三通道日志

运行 APP_TF_RecordTask()，让 ADC 或模拟业务数据每秒写入一条文本记录。

验收标准：

- 文件第一行有 ch0|ch1|ch2 表头。
- 每条记录包含三路数据。
- 文件名包含 RTC 日期时间。
- 达到记录数量限制后可以生成新文件。
- 记录周期由 SysTick 控制。

### 实验 5：拔卡错误处理

在记录运行中移除 SD 卡，观察 RS485_Printf() 输出。

验收标准：

- 能看到 TF write error。
- APP_TF_Recording 被清零。
- 任务不会无限重试。
- 上层可以根据错误码显示“请插入 SD 卡”或进入重新初始化流程。

### 实验 6：配置与 Flash 同步

修改 Flash 中的变比和阈值，重新上电，观察 Config.ini 内容。

验收标准：

- Flash 参数能够恢复到运行变量。
- Config.ini 能反映当前参数。
- 配置保存不在每个周期任务中重复执行。
- 读取配置时检查键名、范围和格式。

### 常见问题排查

#### SD 卡初始化失败

检查供电、CMD、CLK、D0-D3、上拉、电平、SDIO 时钟和 sd_power_on() / sd_card_init() 的返回值。

#### 卡初始化成功但挂载失败

检查 disk_status()、disk_ioctl()、扇区总数、扇区大小、文件系统格式以及逻辑盘号。

#### 能创建文件但内容不完整

检查 f_write() 的实际写入量 written，不能只判断 FRESULT 是否为 FR_OK。检查是否调用 f_sync() 或 f_close()。

#### 复位后文件内容消失

检查是否误用了 FA_CREATE_ALWAYS，是否在记录过程中同步文件，以及是否在掉电前完成关闭。

#### 跨 512 字节边界后数据损坏

检查 SD_Read() / SD_Write() 的 sector、offset、chunk 计算，以及读改写是否使用了完整的 s_sector_buffer。

#### 日志运行一段时间后停止

读取 RS485_Printf() 的错误信息，确认是卡拔出、空间不足、文件数量达到上限，还是记录缓冲区溢出。

### 自测题

#### 题目一

为什么 SD_Write() 写几十个字节时要先读整个扇区？

答案：因为底层 SD 卡以块为单位传输。非整扇区写入必须先读出完整扇区，修改目标范围，再写回完整扇区，才能保留相邻字节。

#### 题目二

为什么 TF_Init() 成功不等于可以立即 f_open()？

答案：TF_Init() 主要确认 SD 卡硬件可以进行块读写。FatFs 还需要 f_mount() 挂载文件系统，之后还要确认目录和路径可用。

#### 题目三

为什么 APP_TF_RecordTask() 不应该放在中断中？

答案：文件系统操作耗时不确定，可能搜索目录、分配簇、访问多个扇区和等待同步。中断中执行会增加实时性风险，应该在普通任务中运行。

#### 题目四

为什么日志周期使用 SysTick，而文件名使用 RTC？

答案：SysTick 适合测量毫秒间隔，RTC 适合表示真实日期和时间。两者职责不同，不能用一个计数器同时替代另一个。

---

## 课程小结

本课真正要掌握的不是若干个 FatFs 函数名，而是从硬件到应用的完整链路：

~~~text
SDIO 引脚和时钟
        ↓
sd_init() / sd_block_read() / sd_block_write()
        ↓
TF_Init() / SD_Read() / SD_Write()
        ↓
disk_initialize() / disk_read() / disk_write() / disk_ioctl()
        ↓
f_mount() / f_open() / f_read() / f_write() / f_sync() / f_close()
        ↓
TF_ManagedInit() / TF_FileWriteAll() / TF_ManagedWrite()
        ↓
APP_TF_Init() / APP_TF_Write() / TF_Save3()
        ↓
APP_TF_RecordTask() + RS485_Printf()
        ↓
可以被电脑读取的配置和日志文件
~~~

当文件无法生成时，按下面的顺序检查：

1. 硬件供电和 SDIO 引脚。
2. sd_init() 和 SD 卡状态。
3. TF_Init() 的容量和扇区信息。
4. diskio 的逻辑扇区读写。
5. f_mount() 的文件系统挂载。
6. f_open() 的路径与访问标志。
7. f_write() 的实际写入量和同步结果。
8. APP_TF_Write() 的命名、缓冲区和业务错误码。
9. RS485_Printf() 的输出和任务状态。

下一课是低功耗与唤醒管理，课件入口为 HTML+Markdown/嵌入式开发：低功耗与唤醒/HTML/index.html；之后是 Bootloader 与升级流程，课件入口为 HTML+Markdown/嵌入式开发：Bootloader与升级/HTML/index.html。

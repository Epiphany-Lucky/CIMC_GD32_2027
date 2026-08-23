# 外部 SPI Flash（GD25Q40E）写入实现设计

## 1. 需求范围

根据用户提供的原理图，在当前 `APP_V1` 工程中实现外部 SPI Flash `GD25Q40E` 的基础读写能力，先完成硬件初始化、状态查询、读 JEDEC ID、扇区擦除、页编程和数据读取；后续再扩展 DMA 版本和配套 HTML 课件。

本次目标是“先把 Flash 写入链路建立起来”，不把 Flash 写操作自动放入周期调度器，也不在上电时自动擦除或写入，避免意外磨损用户数据。

## 2. G1 复杂度判定

### 证据

- 当前工程文件为 `project/Epiphany_GD32_CIMC.uvprojx`，需要增加新的硬件源文件、头文件搜索路径和工程分组文件。
- 当前 `../Function/APP_FLASH.c` 与 `../Function/APP_FLASH.h` 已存在但为空，需要补充应用层接口。
- 当前工程已经包含 GD32F4xx 标准库 SPI 源文件 `gd32f4xx_spi.c`，可以复用现有能力。
- 当前工程没有 `../HardWare/FLASH/` 目录，需要新增 Flash 硬件层。
- 原理图显示外部 Flash 使用 `SPI1`，涉及 GPIO 复用、片选控制、SPI 收发、Flash 写使能、擦除、等待忙状态和工程集成。

### 命中规则

- H1：预计涉及 6 个以上文件：硬件层 `.c/.h`、APP 层 `.c/.h`、公共头文件、工程文件，命中。
- H9：需要修改 Keil 工程配置（源文件分组和 Include Path），命中。
- H7：不新增第三方依赖，直接复用工程内 GD32F4xx 标准外设库，不命中。

### 结论

本任务属于中等复杂度，必须先完成实现前设计并经用户确认后再写入实现代码。

## 3. 原理图确认结果

原理图文件：`D:/desktop/CIMC2026/CIMC_V1/GD32F470 Development Kit V1.0 原理图.pdf`

关键连接如下：

| GD32F470 引脚 | 网络名 | 外部 Flash 功能 |
|---|---|---|
| PB12 | `FLASH_CS` | CS# 片选 |
| PB13 | `SPI_SCK` | CLK 时钟 |
| PB14 | `SPI_MISO` | SO/IO1 主机输入 |
| PB15 | `SPI_MOSI` | SI/IO0 主机输出 |
| 3.3V | VCC | 芯片电源 |
| 3.3V 上拉 | WP#/HOLD# | 非本次 GPIO 控制信号 |

因此本次使用 `SPI1`，PB13/PB14/PB15 配置为 `GPIO_AF_5`，PB12 配置为普通 GPIO 片选输出。

GD25Q40E 是 4 Mbit、即 512 KByte 的 SPI NOR Flash。其页编程和扇区擦除规则必须遵守芯片手册：单页最多 256 Byte，扇区擦除粒度为 4 KByte；写入前必须先写使能，并等待 WIP 忙标志清零。参考：[GigaDevice GD25Q40E 产品页](https://www.gigadevice.com/product/flash/spi-nor-flash/gd25q40e)。

## 4. G2 能力地图核对

### 已有能力复用

- 复用 `../Library/GD32F4xx_standard_peripheral/` 中的 SPI、GPIO、RCU 标准外设库。
- 复用当前工程的分层约定：`HardWare` 存硬件初始化和底层访问，`Function` 存 `APP_` 开头的用户运行函数。
- 参考 `D:/desktop/2027年CIMC培训/081501/APP/Driver/SPI_FLASH/` 中已有的 SPI Flash 驱动，但不直接照搬其中的 DMA 和自动格式化打印逻辑。

### 新增能力

能力地图中目前没有“外部 SPI Flash”条目，因此新增：

1. `HardWare/FLASH`：GD25Q40E 底层 SPI1 初始化、片选、命令收发、状态查询、擦除和页编程。
2. `Function/APP_FLASH`：面向应用的显式擦除、写入、读取和 ID 查询接口。

## 5. 推荐实现方案

### 5.1 硬件层

新增：

- `../HardWare/FLASH/FLASH.h`
- `../HardWare/FLASH/FLASH.c`

硬件层负责：

- SPI1 和 PB12/PB13/PB14/PB15 初始化。
- CS 拉低、拉高和单字节 SPI 交换。
- 读取状态寄存器和 JEDEC ID。
- 写使能、等待写入/擦除完成。
- 4 KByte 扇区擦除。
- 单页编程，禁止一次调用跨越 256 Byte 页边界。
- 连续读取。

第一版采用轮询方式，不启用 DMA。这样先把硬件连接、时序和 Flash 命令链路验证清楚，DMA 放到下一步独立增加，减少首次调试变量。

### 5.2 APP 层

补充：

- `../Function/APP_FLASH.h`
- `../Function/APP_FLASH.c`

APP 层只提供用户调用入口，不在初始化时自动擦写 Flash。建议接口包括：

- `APP_FLASH_Init`
- `APP_FLASH_ReadID`
- `APP_FLASH_EraseSector`
- `APP_FLASH_Write`
- `APP_FLASH_Read`

擦除和写入分开提供：调用者需要先明确擦除，再执行写入；不把“自动擦除整个扇区”隐藏在普通写函数内部，避免覆盖同一扇区中其他数据。

### 5.3 工程集成

需要更新：

- `../HeaderFiles/HeaderFiles.h`：加入 Flash 硬件层和 APP 层头文件。
- `project/Epiphany_GD32_CIMC.uvprojx`：加入 `HardWare/FLASH` Include Path，并把 `FLASH.c`、`APP_FLASH.c` 加入对应工程分组。
- `../Function/Function.c`：只加入 Flash 初始化，不增加自动写入任务。

本次不修改 HTML 课件；等底层代码在工程中形成稳定版本后，再按“原理图 → 结构体 → 初始化 → 命令时序 → APP 调用”的顺序同步编写 Flash 课件。

## 6. 关键 API 与行为约束

### 底层 API

```c
void FLASH_Init(void);
uint32_t FLASH_ReadID(void);
uint8_t FLASH_ReadStatus(void);
uint8_t FLASH_EraseSector(uint32_t address);
uint8_t FLASH_PageProgram(uint32_t address, const uint8_t *data, uint16_t length);
uint8_t FLASH_Read(uint32_t address, uint8_t *data, uint32_t length);
```

### APP API

```c
void APP_FLASH_Init(void);
uint32_t APP_FLASH_ReadID(void);
uint8_t APP_FLASH_EraseSector(uint32_t address);
uint8_t APP_FLASH_Write(uint32_t address, const uint8_t *data, uint32_t length);
uint8_t APP_FLASH_Read(uint32_t address, uint8_t *data, uint32_t length);
```

APP 写入函数负责把连续数据拆分为多个不跨页的页编程操作，但不负责隐式扇区擦除。地址和长度检查放在接口内部，防止越过 512 KByte 存储空间。

## 7. 不在本次实现中的内容

- SPI DMA 收发。
- Flash 读写缓存和掉电保护。
- 文件系统、参数版本管理和磨损均衡。
- 上电自动写入测试字符串。
- 批量擦除 `Bulk Erase`。
- HTML 课件同步更新。

## 8. 验收方式

### 静态检查

- 工程文件包含新的硬件层和 APP 层源文件。
- 头文件引用路径正确。
- 代码采用 UTF-8 编码，中文注释可正常显示。
- APP 层不直接操作 GPIO、SPI 寄存器或 Flash 命令时序。

### 上板验证

1. 读取 JEDEC ID，确认 SPI1、片选和三根 SPI 信号线连接正确。
2. 选择明确的测试地址，执行 4 KByte 扇区擦除。
3. 写入一段短数据。
4. 读取同一地址并逐字节比较。
5. 逻辑分析仪确认 CS、SCK、MOSI、MISO 时序符合 SPI Mode 0。

测试地址不在系统初始化阶段自动执行，避免每次复位都擦写 Flash。

## 9. 待用户确认

按推荐方案进入实现，需要确认以下约定：

1. 第一版先使用轮询 SPI，不加入 DMA；DMA 作为下一步。
2. 普通写接口不自动擦除，擦除由应用显式调用。
3. 同步更新当前 Keil 工程文件，但本轮暂不更新 HTML 课件。

如果以上方案符合预期，即可进入代码实现阶段。

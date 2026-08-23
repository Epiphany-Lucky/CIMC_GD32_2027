# 能力地图

> 位置：项目根 `.ai-governance/capability-map.md`
> 用途：G2 门禁的复用核对基准。

## 项目代码分层约定

| 约定 | 硬件底层 | 用户运行函数 | 登记日期 |
|------|----------|--------------|----------|
| 嵌入式模块分层 | `../HardWare/<MODULE>/`：时钟、GPIO、外设初始化和原始硬件访问 | `../Function/APP_<MODULE>.c/.h`：用户业务、状态机、消抖、事件和调度任务 | 2026-08-19 |

`Function.c` 仅保留系统初始化与调度框架；新增用户运行逻辑必须进入 `APP_*.c/.h`。硬件层不得直接承载 LED 业务、按键事件或其他应用状态机。

## 一、前端组件 / 页面模式

| 能力 | 复用入口 | 适用场景 | 不适用 | 登记日期 |
|------|----------|----------|--------|----------|
| 课程网页视觉样式 | `D:/desktop/2027年CIMC培训/HTML+Markdown/<课程>/HTML/assets/courseware.css` | 课程页面需要统一的深色主题、卡片、代码块、导航和响应式布局时 | 不用于承载课程专属事实或替代 HTML 正文 | 2026-08-20 |
| 课程网页既有交互 | `D:/desktop/2027年CIMC培训/HTML+Markdown/<课程>/HTML/assets/courseware.js` | 课程页面需要既有导航、折叠、代码复制等交互时 | 不在其中写入某一门课的硬件初始化或业务逻辑 | 2026-08-20 |
| 讲授级课程指南注入 | `D:/desktop/2027年CIMC培训/HTML+Markdown/00_课程总览/HTML/assets/lecture-guide.js` | 16 门课需要统一展示开场话术、学习目标、底层到应用、演示、排障、提问和作业时 | 不用于替代课程正文、修改固件或访问网络 | 2026-08-20 |

## 二、共享状态 / hooks / 工具函数

| 能力 | 复用入口 | 适用场景 | 不适用 | 登记日期 |
|------|----------|----------|--------|----------|
| SysTick 系统时基与毫秒延时 | `../User/systick.c`、`../User/systick.h` | 需要使用 GD32F4xx SysTick 产生 1 ms 节拍、阻塞毫秒延时或读取系统毫秒时间时 | 不用于在 SysTick 中断中执行 OLED、通信、Flash 等复杂业务 | 2026-08-19 |
| 六路 GPIO LED 驱动与逻辑状态映射 | `../HardWare/LED/LED.c`、`../HardWare/LED/LED.h` | 使用 GPIOD PD10～PD15、`ucLed[6]` 和 `led_disp()` 控制六路 LED 时 | 不在 LED 驱动中实现长时间阻塞或复杂业务状态机 | 2026-08-19 |
| OLED APP 按行显示与统一刷新封装 | `../Function/APP_OLED.c`、`../Function/APP_OLED.h`，底层复用 `../HardWare/OLED/OLED.c`、`../HardWare/OLED/OLED.h` | 使用用户已移植的 PB8/PB9 软件 I²C OLED 硬件层，需要启动画面、6×8/8×16 ASCII 按行显示、数字显示和显存统一刷新时 | 不在 APP 层直接操作 PB8/PB9，不在本封装中决定 ADC/KEY/RS485 业务页面或注册高频 OLED 调度任务 | 2026-08-21 |
| 五路 GPIO Key 原始输入驱动 | `../HardWare/KEY/KEY.c`、`../HardWare/KEY/KEY.h` | 使用 PE7/PE8/PE9/PE10/PE11，内部上拉、低电平有效，并需要 `key_read_raw()` 或 `key_is_pressed()` 读取普通按键时 | 不在 Key 硬件层实现消抖、单击/长按、组合键或 ebtn 事件状态机；PA0 的 Key6 唤醒 EXTI 不属于普通按键 APP | 2026-08-19 |
| 结构体 Key APP 事件状态机 | `../Function/APP_KEY.c`、`../Function/APP_KEY.h` | 需要在不使用 ebtn 的情况下实现消抖、单击、双击、长按、组合键，或切换到连续采样消抖模式时 | 不在 APP_KEY 中直接控制 LED 或其他外设；业务层通过 `APP_Key_GetEvent()` 取事件 | 2026-08-19 |
| USART0 硬件初始化、轮询收发与 RBNE 接收缓存 | `../HardWare/USART/USART.c`、`../HardWare/USART/USART.h` | 使用 GPIOA PA9/PA10、AF7，以 8N1、无硬件流控方式启用 USART0，并需要字节/字符串发送、RBNE 中断接收、128 字节环形缓存或 APP 层取字节时 | 不在本模块实现文本行组装、命令协议、校验、回显或其他 APP 用户逻辑 | 2026-08-22 |
| USART0 TX DMA、APP 发送包装与超时回传 | `../HardWare/USART/USART.c`、`../HardWare/USART/USART.h`、`../Function/APP_UART.c`、`../Function/APP_UART.h` | 需要使用 DMA1 CH7 / `DMA_SUBPERI4` 将内存中的 8 位数据发送到 USART0，并在 APP 层启动发送或按最后接收字节超时后回传缓存数据时 | 不用于 DMA 接收、USART 空闲中断、DMA 完成中断、二进制协议解析或复杂命令执行 | 2026-08-22 |
| USART1/RS485 TX DMA、DE 控制、RBNE 接收缓存与超时回传 | `../HardWare/USART/USART.c`、`../HardWare/USART/USART.h`、`../Function/APP_RS485.c`、`../Function/APP_RS485.h` | 需要使用 DMA0 CH6 / `DMA_SUBPERI4` 通过 USART1 PA2 发送 RS485 数据，PA1 自动切换 DE，使用 USART1 RBNE 中断与 128 字节环形缓存接收，并按最后接收字节超时后回传数据时 | 不用于 USART1 RX DMA、空闲中断、T3.5 定时、CRC、具体二进制协议解析或自动命令执行；APP 层不直接操作 PA1 | 2026-08-22 |
| 板载 ADC 与 DAC 回读的定时器触发 DMA 采样 | `../HardWare/ADC/ADC.c`、`../HardWare/ADC/ADC.h`、`../Function/APP_ADC.c`、`../Function/APP_ADC.h`、`../HardWare/DAC/DAC.c`、`../HardWare/DAC/DAC.h` | 使用 PC0/ADC0 通道10采集板载 VR1；仅在 PA4 外接到 PC1 时使用 PC1/ADC1 通道11，通过 DMA1 CH0/CH2 和 TIMER3 CH3 连续采样；原始编码直接调用硬件接口，APP_ADC 只负责 V 浮点换算 | 不在 ADC 底层实现滤波、OLED 显示、RS485 协议解析或业务告警；PC1 不作为第二个板载 ADC 接口；不得占用 USART0 的 DMA1 CH7 或 USART1 的 DMA0 CH6 | 2026-08-22 |
| 外部 GD25Q40E SPI Flash 轮询读写 | `../HardWare/FLASH/FLASH.c`、`../HardWare/FLASH/FLASH.h`、`../Function/APP_FLASH.c`、`../Function/APP_FLASH.h` | 使用 SPI1 的 PB12/PB13/PB14/PB15，通过轮询方式完成 GD25Q40E 初始化、JEDEC ID 读取、状态查询、4KB 扇区擦除、256B 页编程和连续读取时 | 不用于 SPI DMA、批量擦除、文件系统、掉电保护或隐式扇区擦除；APP 层必须显式调用擦除接口 | 2026-08-21 |
| PA4 DAC 固定值输出 | `../HardWare/DAC/DAC.c`、`../HardWare/DAC/DAC.h` | 使用 PA4/DAC0_OUT0 输出 12 位固定编码，应用代码直接调用硬件层接口 | 不在本模块实现波形查表、DMA 波形输出或闭环控制；PA4 不作为普通 GPIO 使用；不增加 APP 转发层 | 2026-08-22 |

## 三、后端 Service / Mapper

| 能力 | 复用入口 | 适用场景 | 不适用 | 登记日期 |
|------|----------|----------|--------|----------|
| | | | | |

## 四、权限 / 审计 / 异常 / 日志

| 能力 | 复用入口 | 适用场景 | 不适用 | 登记日期 |
|------|----------|----------|--------|----------|
| | | | | |

## 五、数据库脚本 / 测试数据

| 能力 | 复用入口 | 适用场景 | 不适用 | 登记日期 |
|------|----------|----------|--------|----------|
| | | | | |

## 六、文档模板 / 流程文档

| 能力 | 复用入口 | 适用场景 | 不适用 | 登记日期 |
|------|----------|----------|--------|----------|
| SysTick 课程文档结构 | `D:/desktop/2027年CIMC培训/HTML+Markdown/02_SysTick与系统时基/Markdown/02_SysTick与系统时基.md`、`D:/desktop/2027年CIMC培训/HTML+Markdown/02_SysTick与系统时基/HTML/index.html` | 同步系统时基实现说明、教学代码和验收标准时 | 不用于替代工程源代码或自动证明硬件运行结果 | 2026-08-19 |
| 全课程讲授级页面结构 | `.ai-governance/html-lecture-depth-redesign.md`、`D:/desktop/2027年CIMC培训/HTML+Markdown/00_课程总览/HTML/assets/lecture-guide.js` | 扩展全部课程网页，使教师可以按统一的教学链路直接讲解时 | 不用于修改 `HTML课件` 参考目录、固件或 Markdown 源文件 | 2026-08-20 |

## 七、已知禁区

| 禁区 | 说明 | 正确做法 | 登记日期 |
|------|------|----------|----------|
| 在 SysTick 中断中执行复杂业务 | 1 ms 节拍可能被长耗时业务阻塞，影响其他中断和主循环 | 中断只更新时间与短延时计数，业务放入主循环或状态机 | 2026-08-19 |

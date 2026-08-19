# 嵌入式开发：SPI FLASH

## 主线位置

SPI Flash 是主线最后的非易失存储模块。它把 UART/ADDA/OLED 产生的数据保存下来，但也引入了页、扇区、忙状态和掉电一致性问题。

## 从零理解：SPI Flash 是一座有规则的电子仓库

RAM 像桌面上的草稿，写错一笔可以直接覆盖；Flash 像仓库里的纸质账本，空白页可以把墨写成字，但已经写黑的地方不能凭空变白，必须把一整页或一整片区域重新清空。因此 NOR Flash 的编程通常只能把位从 1 变成 0，想把 0 变回 1，就要进行擦除。页是一次编程的小批量，扇区是必须整体清理的区域。

从应用数据到存储单元，需要经过多层转换：业务数据先交给 `Write_Flash()`，中层根据地址和长度拆分跨页写入，底层再发送写使能、页编程和状态查询命令，最后由 SPI 的 CS、SCK、MOSI、MISO 完成实际移位。应用说的是“保存配置”，Flash 芯片理解的却只是命令码、地址和数据字节。

SPI 是全双工移位总线。读取 Flash 时，主机虽然没有新的有效数据要给器件，但仍然必须提供 SCK，所以驱动发送 dummy byte，利用这 8 个时钟把 Flash 的数据移到 MISO。只拉低 CS 而不发送时钟，器件没有机会输出下一字节。

写入前必须发送写使能，器件在状态寄存器中置起 WEL，后续编程或擦除命令才有资格执行。命令发出后，内部高压电路需要时间真正改变存储单元，WIP 会保持为忙；如果不等待 WIP 清零就立刻发下一条命令，可能读到旧数据、丢失后续命令或破坏事务边界。因此 `spi_flash_wait_for_write_end()` 是对器件内部状态的同步，不是随意添加的延时。

参考工程中一页 256 字节，一个扇区 4096 字节。页编程通常不能跨越页尾：若从页末只剩 10 字节却一次发送 30 字节，很多 NOR Flash 会在页内回卷覆盖开头，而不会自动进入下一页。可靠的 `spi_flash_buffer_write()` 必须计算当前地址距页尾的剩余空间，写完这一页后再递进到下一页。若修改某个字节需要把位从 0 变回 1，则要执行读改写整个扇区。

`Write_Flash()` 返回并不自动等于数据永久可靠。还要验证地址范围、数据长度、擦除条件、WEL/WIP 状态和回读结果；若数据用于掉电保存，还应考虑版本号、校验和、双备份和写入次数。

## 1. SPI 硬件映射

- PB12：CS。
- PB13：SCK。
- PB14：MISO。
- PB15：MOSI。
- SPI1 配合 DMA0 CH3/CH4。

读 ID 是第一项通信验证。CS 拉低后发送命令、24 位地址和数据或 dummy 字节，最后拉高 CS 结束序列。

## 2. 存储几何

- `SPI_FLASH_PAGE_SIZE = 256`：页写边界。
- `SPI_FLASH_SECTOR_SIZE = 4096`：扇区擦除粒度。
- `SPI_FLASH_BUFFER_SIZE = 4096`：共享读写缓冲区。

从页末开始写入时必须拆分；修改一个字节若涉及 0→1，需要执行读改写整个扇区。

## 3. 写入状态机

```text
spi_flash_write_enable() → 发送写/擦除命令 → WIP 置 1 → spi_flash_wait_for_write_end() → WIP 清 0
```

写使能不是永久状态，每次写或擦除前都要重新确认。不能在 WIP 忙期间立即读回并假设操作完成。

## 4. API 分层

- 底层：`spi_flash_send_byte()`、`spi_flash_read_byte()`、CS 和状态轮询。
- 中层：`spi_flash_page_write()`、`spi_flash_buffer_write()`、`spi_flash_buffer_read()`。
- 高层：`Read_Flash()`、`Write_Flash()`、`Flash_Task()`。

`Flash_Task()` 是应用层入口：先调用 `Read_Flash()`，再用 `my_printf(USART0, ...)` 输出 `flash_buffer`，最后调用 `Write_Flash()` 保存业务数据。它不直接操作 CS、命令码或 WIP 状态。

## 5. LittleFS 扩展

当数据从固定地址升级为多个文件或日志时，可以用 LittleFS。适配层把逻辑 `block + off` 转成物理地址：

```text
flash_addr = block × block_size + off
```

`prog_size` 应匹配 256 字节页，`block_size` 应匹配 4096 字节擦除块。文件系统建立在可靠底层驱动之上，不能替代底层读写测试。

## 实验验收

读取 ID；完成跨页写入并回读；验证擦除前后数据；模拟复位或掉电边界；最后完成 LittleFS 挂载、文件写入、读取和卸载。

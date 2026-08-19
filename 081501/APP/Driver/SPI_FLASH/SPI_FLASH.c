#include "SPI_FLASH.h"
#define WRITE            0x02     /* write to memory instruction */
#define WRSR             0x01     /* write status register instruction */
#define WREN             0x06     /* write enable instruction */

#define READ             0x03     /* read from memory instruction */
#define RDSR             0x05     /* read status register instruction  */
#define RDID             0x9F     /* read identification */
#define SE               0x20     /* sector erase instruction */
#define BE               0xC7     /* bulk erase instruction */

#define WIP_FLAG         0x01     /* write in progress(wip)flag */
#define DUMMY_BYTE       0xA5

uint8_t flash_buffer[SPI_FLASH_BUFFER_SIZE];
uint32_t flash_buffer_len = 0U;

static uint8_t s_spi_flash_dma_dummy_tx = DUMMY_BYTE;
static uint8_t s_spi_flash_dma_dummy_rx = 0U;

static void spi_flash_dma_clear_flags(dma_channel_enum channel)
{
    dma_flag_clear(DMA0, channel, DMA_FLAG_FTF);
    dma_flag_clear(DMA0, channel, DMA_FLAG_HTF);
    dma_flag_clear(DMA0, channel, DMA_FLAG_TAE);
    dma_flag_clear(DMA0, channel, DMA_FLAG_SDE);
    dma_flag_clear(DMA0, channel, DMA_FLAG_FEE);
}

static void spi_flash_dma_transfer(const uint8_t *tx_buf, uint8_t *rx_buf, uint16_t length)
{
    dma_single_data_parameter_struct dma_init_struct;
    uint32_t tx_addr;
    uint32_t rx_addr;
    uint32_t tx_inc;
    uint32_t rx_inc;

    if (length == 0U) {
        return;
    }

    tx_addr = (tx_buf != NULL) ? (uint32_t)tx_buf : (uint32_t)&s_spi_flash_dma_dummy_tx;
    rx_addr = (rx_buf != NULL) ? (uint32_t)rx_buf : (uint32_t)&s_spi_flash_dma_dummy_rx;
    tx_inc = (tx_buf != NULL) ? DMA_MEMORY_INCREASE_ENABLE : DMA_MEMORY_INCREASE_DISABLE;
    rx_inc = (rx_buf != NULL) ? DMA_MEMORY_INCREASE_ENABLE : DMA_MEMORY_INCREASE_DISABLE;

    dma_deinit(DMA0, DMA_CH3);
    dma_deinit(DMA0, DMA_CH4);
    spi_flash_dma_clear_flags(DMA_CH3);
    spi_flash_dma_clear_flags(DMA_CH4);

    dma_single_data_para_struct_init(&dma_init_struct);
    dma_init_struct.periph_addr = (uint32_t)&SPI_DATA(SPI1);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.memory0_addr = rx_addr;
    dma_init_struct.memory_inc = rx_inc;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.circular_mode = DMA_CIRCULAR_MODE_DISABLE;
    dma_init_struct.direction = DMA_PERIPH_TO_MEMORY;
    dma_init_struct.number = length;
    dma_init_struct.priority = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(DMA0, DMA_CH3, &dma_init_struct);
    dma_channel_subperipheral_select(DMA0, DMA_CH3, DMA_SUBPERI0);

    dma_single_data_para_struct_init(&dma_init_struct);
    dma_init_struct.periph_addr = (uint32_t)&SPI_DATA(SPI1);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.memory0_addr = tx_addr;
    dma_init_struct.memory_inc = tx_inc;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.circular_mode = DMA_CIRCULAR_MODE_DISABLE;
    dma_init_struct.direction = DMA_MEMORY_TO_PERIPH;
    dma_init_struct.number = length;
    dma_init_struct.priority = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(DMA0, DMA_CH4, &dma_init_struct);
    dma_channel_subperipheral_select(DMA0, DMA_CH4, DMA_SUBPERI0);

    dma_channel_enable(DMA0, DMA_CH3);
    dma_channel_enable(DMA0, DMA_CH4);
    spi_dma_enable(SPI1, SPI_DMA_RECEIVE);
    spi_dma_enable(SPI1, SPI_DMA_TRANSMIT);

    while (RESET == dma_flag_get(DMA0, DMA_CH3, DMA_FLAG_FTF)) {
    }

    while (RESET == spi_i2s_flag_get(SPI1, SPI_FLAG_TBE)) {
    }
    while (SET == spi_i2s_flag_get(SPI1, SPI_FLAG_TRANS)) {
    }

    spi_dma_disable(SPI1, SPI_DMA_RECEIVE);
    spi_dma_disable(SPI1, SPI_DMA_TRANSMIT);
    dma_channel_disable(DMA0, DMA_CH3);
    dma_channel_disable(DMA0, DMA_CH4);
    spi_flash_dma_clear_flags(DMA_CH3);
    spi_flash_dma_clear_flags(DMA_CH4);
}

static void spi_flash_send_cmd_only(uint8_t cmd)
{
    spi_flash_dma_transfer(&cmd, NULL, 1U);
}

static void spi_flash_send_cmd_addr(uint8_t cmd, uint32_t addr)
{
    uint8_t frame[4];

    frame[0] = cmd;
    frame[1] = (uint8_t)((addr & 0xFF0000U) >> 16);
    frame[2] = (uint8_t)((addr & 0x00FF00U) >> 8);
    frame[3] = (uint8_t)(addr & 0x0000FFU);

    spi_flash_dma_transfer(frame, NULL, sizeof(frame));
}

void spi_flash_init(void)
{
    //开启外部时钟和SPI1时钟
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_SPI1);
    rcu_periph_clock_enable(RCU_DMA0);

    //配置PB12--CS
    gpio_mode_set(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_12);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12);
    gpio_bit_set(GPIOB, GPIO_PIN_12);   

	//PB13-15复用为spi
    gpio_af_set(GPIOB, GPIO_AF_5, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);
    gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE,
                  GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ,
                            GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);

    //spi模式
    spi_parameter_struct spi_init_struct;

    spi_i2s_deinit(SPI1);
    spi_struct_para_init(&spi_init_struct);

    spi_init_struct.device_mode = SPI_MASTER;//主机
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;//全双工
    spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT;//8位数据传输
    spi_init_struct.nss = SPI_NSS_SOFT;//软件片选
    spi_init_struct.endian = SPI_ENDIAN_MSB;//高位先发
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;//模式0
    spi_init_struct.prescale = SPI_PSC_8;//低速

    spi_init(SPI1, &spi_init_struct);//初始化
    spi_enable(SPI1);//使能
}

//擦除一个扇区的部分内容
void spi_flash_sector_erase(uint32_t sector_addr)
{
    /* send write enable instruction */
    spi_flash_write_enable();

    /* sector erase */
    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();
    spi_flash_send_cmd_addr(SE, sector_addr);
    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();

    /* wait the end of flash writing */
    spi_flash_wait_for_write_end();
}

//从某个地址开始，擦除指定长度的数据；如果擦除范围没有覆盖完整扇区，就先把不该擦掉的数据读出来，擦完整个扇区后再写回去。
static uint8_t sector_buf[SPI_FLASH_SECTOR_SIZE];

void spi_flash_buffer_erase(uint32_t start_addr, uint32_t num_byte_to_erase)
{

    uint32_t sector_base;
    uint32_t sector_offset;
    uint32_t erase_len_in_sector;
    uint32_t remain_len;
    uint32_t suffix_offset;
    uint32_t suffix_len;

    if (num_byte_to_erase == 0) {
        return;
    }

    remain_len = num_byte_to_erase;

    while (remain_len > 0) {
        /*
         * 1. 计算当前地址所在扇区的起始地址
         */
        sector_offset = start_addr % SPI_FLASH_SECTOR_SIZE;
        sector_base = start_addr - sector_offset;

        /*
         * 2. 计算本轮要在当前扇区内擦除多少字节
         */
        erase_len_in_sector = SPI_FLASH_SECTOR_SIZE - sector_offset;

        if (erase_len_in_sector > remain_len) {
            erase_len_in_sector = remain_len;
        }

        /*
         * 3. 如果刚好覆盖完整扇区，直接擦除，不需要备份
         */
        if ((sector_offset == 0) && (erase_len_in_sector == SPI_FLASH_SECTOR_SIZE)) {
            spi_flash_sector_erase(sector_base);
        } else {
            /*
             * 4. 没有覆盖完整扇区，需要保护扇区中不该擦除的数据
             */
            spi_flash_buffer_read(sector_buf, sector_base, SPI_FLASH_SECTOR_SIZE);

            spi_flash_sector_erase(sector_base);

            /*
             * 5. 写回前半段保留数据
             */
            if (sector_offset > 0) {
                spi_flash_buffer_write(sector_buf,
                                       sector_base,
                                       sector_offset);
            }

            /*
             * 6. 写回后半段保留数据
             */
            suffix_offset = sector_offset + erase_len_in_sector;
            suffix_len = SPI_FLASH_SECTOR_SIZE - suffix_offset;

            if (suffix_len > 0) {
                spi_flash_buffer_write(&sector_buf[suffix_offset],
                                       sector_base + suffix_offset,
                                       suffix_len);
            }
        }

        /*
         * 7. 进入下一段
         */
        start_addr += erase_len_in_sector;
        remain_len -= erase_len_in_sector;
    }
}
//整片擦除
void spi_flash_bulk_erase(void)
{
    /* send write enable instruction */
    spi_flash_write_enable();

    /* bulk erase */
    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();
    spi_flash_send_cmd_only(BE);
    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();

    /* wait the end of flash writing */
    spi_flash_wait_for_write_end();
}
//整页写入
void spi_flash_page_write(uint8_t* pbuffer, uint32_t write_addr, uint16_t num_byte_to_write)
{
    uint8_t cmd[4];
    uint16_t page_offset;
    uint16_t page_remain;

    if (num_byte_to_write == 0) {
        return;
    }

    page_offset = write_addr % SPI_FLASH_PAGE_SIZE;
    page_remain = SPI_FLASH_PAGE_SIZE - page_offset;

    if (num_byte_to_write > page_remain) {
        num_byte_to_write = page_remain;
    }

    spi_flash_write_enable();

    SPI_FLASH_CS_LOW();

    cmd[0] = WRITE;
    cmd[1] = (uint8_t)((write_addr & 0xFF0000U) >> 16);
    cmd[2] = (uint8_t)((write_addr & 0x00FF00U) >> 8);
    cmd[3] = (uint8_t)(write_addr & 0x0000FFU);
    spi_flash_dma_transfer(cmd, NULL, sizeof(cmd));
    spi_flash_dma_transfer(pbuffer, NULL, num_byte_to_write);

    SPI_FLASH_CS_HIGH();

    spi_flash_wait_for_write_end();
}

//把 RAM 里的一段连续数据，写入外部 Flash 的任意地址；如果写入长度跨页，它会自动拆成多次
void spi_flash_buffer_write(uint8_t* pbuffer,uint32_t write_addr,uint32_t num_byte_to_write)
{
    uint32_t page_offset;
    uint32_t page_remain;
    uint32_t write_len;

    if (num_byte_to_write == 0) {
        return;
    }

    while (num_byte_to_write > 0) {
        /*
         * 当前地址在本页内的偏移
         */
        page_offset = write_addr % SPI_FLASH_PAGE_SIZE;

        /*
         * 当前页还剩多少空间
         */
        page_remain = SPI_FLASH_PAGE_SIZE - page_offset;

        /*
         * 本次最多只能写到当前页末尾
         */
        if (num_byte_to_write < page_remain) {
            write_len = num_byte_to_write;
        } else {
            write_len = page_remain;
        }

        /*
         * 执行一次页内写入
         */
        spi_flash_page_write(pbuffer, write_addr, write_len);

        /*
         * 地址、指针、剩余长度同步向后移动
         */
        write_addr += write_len;
        pbuffer += write_len;
        num_byte_to_write -= write_len;
    }
}

//在flash的read_addr地址开始读取num_byte_to_read个字节放到RAM的pbuffer
void spi_flash_buffer_read(uint8_t* pbuffer, uint32_t read_addr, uint16_t num_byte_to_read)
{
    /* select the flash: chip slect low */
    SPI_FLASH_CS_LOW();

    spi_flash_send_cmd_addr(READ, read_addr);
    spi_flash_dma_transfer(NULL, pbuffer, num_byte_to_read);

    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();
}

//读取设备ID
uint32_t spi_flash_read_id(void)
{
    uint8_t id_buf[3];
    uint32_t temp = 0;

    //拉低
    SPI_FLASH_CS_LOW();

    /* 发送指令 */
    spi_flash_send_cmd_only(RDID);

    //连续读三次
    spi_flash_dma_transfer(NULL, id_buf, sizeof(id_buf));

	  //拉高
    SPI_FLASH_CS_HIGH();

    temp = ((uint32_t)id_buf[0] << 16) | ((uint32_t)id_buf[1] << 8) | id_buf[2];

    return temp;
}

//启动一次连续的读取流程
void spi_flash_start_read_sequence(uint32_t read_addr)
{
    SPI_FLASH_CS_LOW();
    spi_flash_send_cmd_addr(READ, read_addr);
}
//读取 Flash 当前输出位置的 1 个字节。
uint8_t spi_flash_read_byte(void)
{
    return(spi_flash_send_byte(DUMMY_BYTE));
}

//通过 SPI 发出 1 个字节，同时接收 1 个字节，并把接收到的字节返回。
uint8_t spi_flash_send_byte(uint8_t byte)
{
    uint8_t rx_byte;

    spi_flash_dma_transfer(&byte, &rx_byte, 1U);

    return rx_byte;
}

//一次发 2 个字节宽度的数据
uint16_t spi_flash_send_halfword(uint16_t half_word)
{
    uint8_t tx_buf[2];
    uint8_t rx_buf[2];

    tx_buf[0] = (uint8_t)(half_word >> 8);
    tx_buf[1] = (uint8_t)(half_word & 0xFFU);
    spi_flash_dma_transfer(tx_buf, rx_buf, sizeof(tx_buf));

    return (uint16_t)(((uint16_t)rx_buf[0] << 8) | rx_buf[1]);
}

//发送写使能命令，让 Flash 允许后续写入或擦除。
void spi_flash_write_enable(void)
{
    SPI_FLASH_CS_LOW();

    spi_flash_send_cmd_only(WREN);

    SPI_FLASH_CS_HIGH();
}

//不断读取 Flash 状态寄存器，等待写入或擦除完成。
void spi_flash_wait_for_write_end(void)
{
    uint8_t flash_status = 0;

    SPI_FLASH_CS_LOW();

    spi_flash_send_cmd_only(RDSR);

    do {
        flash_status = spi_flash_send_byte(DUMMY_BYTE);
    } while ((flash_status & WIP_FLAG) == SET);

    SPI_FLASH_CS_HIGH();
}

void Read_Flash(uint32_t addr, uint16_t num_byte_to_read)
{
    if (num_byte_to_read > SPI_FLASH_BUFFER_SIZE) {
        num_byte_to_read = SPI_FLASH_BUFFER_SIZE;
    }

    flash_buffer_len = num_byte_to_read;

    if (num_byte_to_read == 0U) {
        return;
    }

    spi_flash_buffer_read(flash_buffer, addr, num_byte_to_read);
}

void Write_Flash(uint32_t addr, const char *format, ...)
{
    va_list args;
    int write_len;

    if (format == NULL) {
        return;
    }

    va_start(args, format);
    write_len = vsnprintf((char *)flash_buffer, SPI_FLASH_BUFFER_SIZE, format, args);
    va_end(args);

    if (write_len <= 0) {
        flash_buffer_len = 0U;
        return;
    }

    if ((uint32_t)write_len >= SPI_FLASH_BUFFER_SIZE) {
        write_len = SPI_FLASH_BUFFER_SIZE - 1;
    }

    flash_buffer_len = (uint32_t)write_len;

    spi_flash_buffer_erase(addr, flash_buffer_len);
    spi_flash_buffer_write(flash_buffer, addr, flash_buffer_len);
}

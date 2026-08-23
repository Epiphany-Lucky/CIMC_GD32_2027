#include "FLASH.h"
#include "systick.h"

#define FLASH_SPI_TRANSFER_TIMEOUT 100000U
#define FLASH_READY_TIMEOUT_MS     5000U

static uint8_t s_flash_initialized;

static uint8_t flash_address_is_valid(uint32_t address, uint32_t length)
{
    if (length == 0U)
    {
        return (address <= FLASH_CAPACITY_BYTES) ? 1U : 0U;
    }

    if (address >= FLASH_CAPACITY_BYTES)
    {
        return 0U;
    }

    return (length <= (FLASH_CAPACITY_BYTES - address)) ? 1U : 0U;
}

static FLASH_Status flash_spi_transfer(uint8_t tx_data, uint8_t *rx_data)
{
    uint32_t timeout;

    timeout = FLASH_SPI_TRANSFER_TIMEOUT;
    while (RESET == spi_i2s_flag_get(FLASH_SPI_PERIPH, SPI_FLAG_TBE))
    {
        if (timeout-- == 0U)
        {
            return FLASH_STATUS_TIMEOUT;
        }
    }

    spi_i2s_data_transmit(FLASH_SPI_PERIPH, tx_data);

    timeout = FLASH_SPI_TRANSFER_TIMEOUT;
    while (RESET == spi_i2s_flag_get(FLASH_SPI_PERIPH, SPI_FLAG_RBNE))
    {
        if (timeout-- == 0U)
        {
            return FLASH_STATUS_TIMEOUT;
        }
    }

    if (rx_data != 0)
    {
        *rx_data = (uint8_t)spi_i2s_data_receive(FLASH_SPI_PERIPH);
    }
    else
    {
        (void)spi_i2s_data_receive(FLASH_SPI_PERIPH);
    }

    timeout = FLASH_SPI_TRANSFER_TIMEOUT;
    while (SET == spi_i2s_flag_get(FLASH_SPI_PERIPH, SPI_FLAG_TRANS))
    {
        if (timeout-- == 0U)
        {
            return FLASH_STATUS_TIMEOUT;
        }
    }

    return FLASH_STATUS_OK;
}

static FLASH_Status flash_send_address(uint32_t address)
{
    FLASH_Status status;

    status = flash_spi_transfer((uint8_t)(address >> 16U), 0);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    status = flash_spi_transfer((uint8_t)(address >> 8U), 0);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return flash_spi_transfer((uint8_t)address, 0);
}

static FLASH_Status flash_write_enable(void)
{
    FLASH_Status status;
    uint8_t status_reg;

    FLASH_CS_LOW();
    status = flash_spi_transfer(FLASH_CMD_WRITE_ENABLE, 0);
    FLASH_CS_HIGH();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    status_reg = FLASH_ReadStatus();
    return ((status_reg & FLASH_STATUS_WEL) != 0U)
               ? FLASH_STATUS_OK
               : FLASH_STATUS_ERROR;
}

static FLASH_Status flash_wait_ready(void)
{
    uint32_t start_time;

    start_time = get_system_ms();
    while ((FLASH_ReadStatus() & FLASH_STATUS_WIP) != 0U)
    {
        if ((get_system_ms() - start_time) >= FLASH_READY_TIMEOUT_MS)
        {
            return FLASH_STATUS_TIMEOUT;
        }
    }

    return FLASH_STATUS_OK;
}

void FLASH_Init(void)
{
    spi_parameter_struct spi_init_struct;

    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_SPI1);

    /* PB12 为普通推挽输出，空闲时片选必须保持高电平。 */
    gpio_mode_set(FLASH_CS_PORT,
                  GPIO_MODE_OUTPUT,
                  GPIO_PUPD_NONE,
                  FLASH_CS_PIN);
    gpio_output_options_set(FLASH_CS_PORT,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            FLASH_CS_PIN);
    FLASH_CS_HIGH();

    /* PB13/PB14/PB15 分别为 SCK、MISO、MOSI，均使用 AF5。 */
    gpio_af_set(FLASH_SPI_PORT, FLASH_SPI_AF, FLASH_SPI_PINS);
    gpio_mode_set(FLASH_SPI_PORT,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  FLASH_SPI_PINS);
    gpio_output_options_set(FLASH_SPI_PORT,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            FLASH_SPI_PINS);

    /* GD25Q40E 使用 SPI Mode 0，高位先发，软件控制片选。 */
    spi_i2s_deinit(FLASH_SPI_PERIPH);
    spi_struct_para_init(&spi_init_struct);
    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.endian = SPI_ENDIAN_MSB;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi_init_struct.prescale = SPI_PSC_8;
    spi_init(FLASH_SPI_PERIPH, &spi_init_struct);
    spi_enable(FLASH_SPI_PERIPH);

    s_flash_initialized = 1U;
}

uint8_t FLASH_ReadStatus(void)
{
    FLASH_Status status;
    uint8_t status_reg = 0xFFU;

    if (s_flash_initialized == 0U)
    {
        return 0xFFU;
    }

    FLASH_CS_LOW();
    status = flash_spi_transfer(FLASH_CMD_READ_STATUS, 0);
    if (status == FLASH_STATUS_OK)
    {
        status = flash_spi_transfer(0xFFU, &status_reg);
    }
    FLASH_CS_HIGH();

    return (status == FLASH_STATUS_OK) ? status_reg : 0xFFU;
}

uint32_t FLASH_ReadID(void)
{
    FLASH_Status status;
    uint8_t manufacturer_id = 0U;
    uint8_t memory_type = 0U;
    uint8_t capacity_id = 0U;

    if (s_flash_initialized == 0U)
    {
        return 0U;
    }

    status = flash_wait_ready();
    if (status != FLASH_STATUS_OK)
    {
        return 0U;
    }

    FLASH_CS_LOW();
    status = flash_spi_transfer(FLASH_CMD_READ_ID, 0);
    if (status == FLASH_STATUS_OK)
    {
        status = flash_spi_transfer(0xFFU, &manufacturer_id);
    }
    if (status == FLASH_STATUS_OK)
    {
        status = flash_spi_transfer(0xFFU, &memory_type);
    }
    if (status == FLASH_STATUS_OK)
    {
        status = flash_spi_transfer(0xFFU, &capacity_id);
    }
    FLASH_CS_HIGH();

    if (status != FLASH_STATUS_OK)
    {
        return 0U;
    }

    return ((uint32_t)manufacturer_id << 16U) |
           ((uint32_t)memory_type << 8U) |
           capacity_id;
}

FLASH_Status FLASH_EraseSector(uint32_t address)
{
    FLASH_Status status;
    uint32_t sector_address;

    if ((s_flash_initialized == 0U) ||
        (address >= FLASH_CAPACITY_BYTES))
    {
        return FLASH_STATUS_INVALID_PARAM;
    }

    status = flash_wait_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    status = flash_write_enable();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    sector_address = address & ~(FLASH_SECTOR_SIZE - 1U);
    FLASH_CS_LOW();
    status = flash_spi_transfer(FLASH_CMD_SECTOR_ERASE, 0);
    if (status == FLASH_STATUS_OK)
    {
        status = flash_send_address(sector_address);
    }
    FLASH_CS_HIGH();

    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return flash_wait_ready();
}

FLASH_Status FLASH_PageProgram(uint32_t address,
                               const uint8_t *data,
                               uint16_t length)
{
    FLASH_Status status;
    uint32_t page_offset;
    uint16_t index;

    if ((s_flash_initialized == 0U) ||
        (data == 0) ||
        (length == 0U) ||
        (length > FLASH_PAGE_SIZE) ||
        (flash_address_is_valid(address, length) == 0U))
    {
        return FLASH_STATUS_INVALID_PARAM;
    }

    page_offset = address & (FLASH_PAGE_SIZE - 1U);
    if ((page_offset + length) > FLASH_PAGE_SIZE)
    {
        return FLASH_STATUS_INVALID_PARAM;
    }

    status = flash_wait_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    status = flash_write_enable();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    FLASH_CS_LOW();
    status = flash_spi_transfer(FLASH_CMD_PAGE_PROGRAM, 0);
    if (status == FLASH_STATUS_OK)
    {
        status = flash_send_address(address);
    }
    for (index = 0U; (index < length) && (status == FLASH_STATUS_OK); index++)
    {
        status = flash_spi_transfer(data[index], 0);
    }
    FLASH_CS_HIGH();

    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return flash_wait_ready();
}

FLASH_Status FLASH_Read(uint32_t address, uint8_t *data, uint32_t length)
{
    FLASH_Status status;
    uint32_t index;

    if ((s_flash_initialized == 0U) ||
        (data == 0) ||
        (length == 0U) ||
        (flash_address_is_valid(address, length) == 0U))
    {
        return FLASH_STATUS_INVALID_PARAM;
    }

    status = flash_wait_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    FLASH_CS_LOW();
    status = flash_spi_transfer(FLASH_CMD_READ_DATA, 0);
    if (status == FLASH_STATUS_OK)
    {
        status = flash_send_address(address);
    }
    for (index = 0U; (index < length) && (status == FLASH_STATUS_OK); index++)
    {
        status = flash_spi_transfer(0xFFU, &data[index]);
    }
    FLASH_CS_HIGH();

    return status;
}

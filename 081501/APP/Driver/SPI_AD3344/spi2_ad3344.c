#include "spi2_ad3344.h"

/*
 * Initialize the shared SPI0 bus and three software chip-select outputs.
 * SPI0 is on APB2 (120 MHz in the current clock tree); PSC=16 gives 7.5 MHz,
 * below the AD3344 10 MHz limit.
 */
void ad3344_spi_init(void)
{
    spi_parameter_struct spi_init_struct;

    rcu_periph_clock_enable(AD3344_SPI_GPIO_RCU);
    rcu_periph_clock_enable(AD3344_CS0_RCU);
    rcu_periph_clock_enable(AD3344_CS1_RCU);
    rcu_periph_clock_enable(AD3344_CS2_RCU);
    rcu_periph_clock_enable(AD3344_SPI_RCU);

    /* Deassert every device before switching the shared pins to SPI mode. */
    gpio_mode_set(AD3344_CS0_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE,
                  AD3344_CS0_PIN | AD3344_CS1_PIN);
    gpio_output_options_set(AD3344_CS0_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ,
                            AD3344_CS0_PIN | AD3344_CS1_PIN);
    gpio_mode_set(AD3344_CS2_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE,
                  AD3344_CS2_PIN);
    gpio_output_options_set(AD3344_CS2_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_2MHZ,
                            AD3344_CS2_PIN);
    AD3344_CS_ALL_HIGH();

    gpio_af_set(AD3344_SPI_GPIO_PORT, AD3344_SPI_GPIO_AF,
                AD3344_SPI_SCK_PIN | AD3344_SPI_MISO_PIN | AD3344_SPI_MOSI_PIN);
    gpio_mode_set(AD3344_SPI_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE,
                  AD3344_SPI_SCK_PIN | AD3344_SPI_MISO_PIN | AD3344_SPI_MOSI_PIN);
    gpio_output_options_set(AD3344_SPI_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ,
                            AD3344_SPI_SCK_PIN | AD3344_SPI_MISO_PIN | AD3344_SPI_MOSI_PIN);

    spi_i2s_deinit(AD3344_SPI);
    spi_struct_para_init(&spi_init_struct);

    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.frame_size = SPI_FRAMESIZE_16BIT;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.endian = SPI_ENDIAN_MSB;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_2EDGE;
    spi_init_struct.prescale = SPI_PSC_16;

    spi_init(AD3344_SPI, &spi_init_struct);
    spi_enable(AD3344_SPI);
}

uint16_t ad3344_spi_txrx16bit(uint16_t tx)
{
    uint32_t timeout;
    uint16_t rx;

    /* Clear stale receive data before starting a new 16-bit frame. */
    while (SET == spi_i2s_flag_get(AD3344_SPI, SPI_FLAG_RBNE))
    {
        (void)spi_i2s_data_receive(AD3344_SPI);
    }

    timeout = SPI_TXRX_TIMEOUT;
    while (RESET == spi_i2s_flag_get(AD3344_SPI, SPI_FLAG_TBE))
    {
        if (--timeout == 0U)
        {
            return 0U;
        }
    }
    spi_i2s_data_transmit(AD3344_SPI, tx);

    timeout = SPI_TXRX_TIMEOUT;
    while (RESET == spi_i2s_flag_get(AD3344_SPI, SPI_FLAG_RBNE))
    {
        if (--timeout == 0U)
        {
            return 0U;
        }
    }
    rx = (uint16_t)spi_i2s_data_receive(AD3344_SPI);

    timeout = SPI_TXRX_TIMEOUT;
    while (SET == spi_i2s_flag_get(AD3344_SPI, SPI_FLAG_TRANS))
    {
        if (--timeout == 0U)
        {
            break;
        }
    }

    return rx;
}

/*!
    \file    gd30ad3344.c
    \brief   GD30AD3344 driver on shared SPI0, CS0 = PC4
*/

#include "gd30ad3344.h"

uint16_t ADC_Config[2] = {0};
uint16_t AD3344_CONFIG;

void delay_us(uint32_t t)
{
    uint16_t i;

    while (t--)
    {
        i = 10U;
        while (i--)
        {
        }
    }
}

static void ad3344_cs0_begin(uint32_t delay_time_us)
{
    AD3344_CS_ALL_HIGH();
    delay_us(10U);
    AD3344_CS0_LOW();
    delay_us(delay_time_us);
}

static void ad3344_cs0_end(uint32_t delay_time_us)
{
    AD3344_CS0_HIGH();
    delay_us(delay_time_us);
}

uint16_t AD3344_Send_Data(uint16_t config_d)
{
    return ad3344_spi_txrx16bit(config_d);
}

uint16_t ad3344_read_data32(uint16_t config_d, uint16_t *config)
{
    uint16_t data;

    data = AD3344_Send_Data(config_d);
    *config = AD3344_Send_Data(0U);
    return data;
}

uint16_t ad3344_read_data16(uint16_t config_d)
{
    uint16_t data;

    ad3344_cs0_begin(1000U);
    data = AD3344_Send_Data(config_d);
    ad3344_cs0_end(10000U);
    return data;
}

uint16_t ad3344_read_regs(uint8_t addr)
{
    uint16_t reg_rtu;

    ad3344_cs0_begin(1000U);
    AD3344_Send_Data(addr);
    reg_rtu = AD3344_Send_Data(0U);
    ad3344_cs0_end(10000U);
    return reg_rtu;
}

void ad3344_init(uint16_t config_d)
{
    AD3344_CONFIG = config_d;
    ad3344_cs0_begin(1000U);

#ifdef BIT32_TRANS_CYCLE
    ad3344_read_data32(config_d, ADC_Config);
#else
    ad3344_spi_txrx16bit(config_d);
#endif
    delay_us(100U);
    ad3344_cs0_end(1000U);
}

void ad3344_stop_conver(void)
{
    AD3344_CONFIG |= AD3344_REG_CONFIG_MODE_SINGLE;
    ad3344_cs0_begin(10U);

#ifdef BIT32_TRANS_CYCLE
    ad3344_read_data32(AD3344_CONFIG, ADC_Config);
#else
    ad3344_spi_txrx16bit(AD3344_CONFIG);
#endif

    ad3344_cs0_end(10U);
}

void ad3344_reset(void)
{
    ad3344_cs0_begin(10U);

#ifdef BIT32_TRANS_CYCLE
    ad3344_read_data32(AD3344_CONFIG_DEFAULT, ADC_Config);
#else
    ad3344_spi_txrx16bit(AD3344_CONFIG_DEFAULT);
#endif

    ad3344_cs0_end(10U);
}

void ad3344_init_ain0_2v048(void)
{
    ad3344_spi_init();
    delay_us(1000U);
    ad3344_init(AD3344_CONFIG_AIN0_2V048);
}

uint16_t ad3344_read_conv(void)
{
    uint16_t code;

    ad3344_cs0_begin(10U);
    code = ad3344_spi_txrx16bit(0x0000U);
    ad3344_cs0_end(10U);
    return code;
}

float ad3344_read_voltage(void)
{
    return AD3344_CODE_TO_VOLT(ad3344_read_conv());
}

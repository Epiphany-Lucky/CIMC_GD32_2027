#ifndef __SPI2_AD3344_H
#define __SPI2_AD3344_H

#include "gd32f4xx.h"
#include <stdint.h>

/*
 * Legacy filename retained to avoid project-reference churn.
 * The shared AD3344 bus is SPI0 on GPIOA:
 *   SCK  = PA5, MISO/DRDY = PA6, MOSI = PA7
 *   CS0  = PC4 (original PT100 AD3344)
 *   CS1  = PC5 (INAAD3344)
 *   CS2  = PB0 (reserved)
 */
#define AD3344_SPI                      SPI0
#define AD3344_SPI_RCU                  RCU_SPI0

#define AD3344_SPI_GPIO_RCU             RCU_GPIOA
#define AD3344_SPI_GPIO_PORT            GPIOA
#define AD3344_SPI_SCK_PIN              GPIO_PIN_5
#define AD3344_SPI_MISO_PIN             GPIO_PIN_6
#define AD3344_SPI_MOSI_PIN             GPIO_PIN_7
#define AD3344_SPI_GPIO_AF              GPIO_AF_5

#define AD3344_CS0_RCU                  RCU_GPIOC
#define AD3344_CS0_PORT                 GPIOC
#define AD3344_CS0_PIN                  GPIO_PIN_4

#define AD3344_CS1_RCU                  RCU_GPIOC
#define AD3344_CS1_PORT                 GPIOC
#define AD3344_CS1_PIN                  GPIO_PIN_5

#define AD3344_CS2_RCU                  RCU_GPIOB
#define AD3344_CS2_PORT                 GPIOB
#define AD3344_CS2_PIN                  GPIO_PIN_0

#define AD3344_CS0_LOW()                gpio_bit_reset(AD3344_CS0_PORT, AD3344_CS0_PIN)
#define AD3344_CS0_HIGH()               gpio_bit_set(AD3344_CS0_PORT, AD3344_CS0_PIN)
#define AD3344_CS1_LOW()                gpio_bit_reset(AD3344_CS1_PORT, AD3344_CS1_PIN)
#define AD3344_CS1_HIGH()               gpio_bit_set(AD3344_CS1_PORT, AD3344_CS1_PIN)
#define AD3344_CS2_LOW()                gpio_bit_reset(AD3344_CS2_PORT, AD3344_CS2_PIN)
#define AD3344_CS2_HIGH()               gpio_bit_set(AD3344_CS2_PORT, AD3344_CS2_PIN)

#define AD3344_CS_ALL_HIGH()            \
    do                                  \
    {                                   \
        AD3344_CS0_HIGH();              \
        AD3344_CS1_HIGH();              \
        AD3344_CS2_HIGH();              \
    } while (0)

/* Compatibility aliases used by the original single-channel driver. */
#define AD3344_CS_LOW()                 AD3344_CS0_LOW()
#define AD3344_CS_HIGH()                AD3344_CS0_HIGH()
#define SPI_CLR_CS()                    AD3344_CS0_LOW()
#define SPI_SET_CS()                    AD3344_CS0_HIGH()

#define SPI_TXRX_TIMEOUT                100000U

/* ---------------- API ---------------- */

void ad3344_spi_init(void);
uint16_t ad3344_spi_txrx16bit(uint16_t tx);

#endif /* __SPI2_AD3344_H */

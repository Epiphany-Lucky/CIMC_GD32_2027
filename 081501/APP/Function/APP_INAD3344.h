#ifndef __APP_INAD3344_H
#define __APP_INAD3344_H

#include "HeaderFiles.h"

#define INAD3344_CONVERSION_MS       1U
#define INAD3344_LSB_4V096           (4.096f / 32768.0f)

#define INAD3344_FILTER_ENABLE       1U
#define INAD3344_FILTER_AVG_COUNT    4U
#define INAD3344_DIFF_THRESHOLD_ADC  4096L
#define INAD3344_SETTLE_ENABLE       1U

#define INAD3344_CONFIG_AIN1_4V096  (AD3344_REG_CONFIG_OS_SINGLE     \
                                    | AD3344_REG_CONFIG_MUX_SINGLE_1 \
                                    | AD3344_REG_CONFIG_PGA_4_096V   \
                                    | AD3344_REG_CONFIG_MODE_SINGLE  \
                                    | AD3344_REG_CONFIG_DR_1000SPS   \
                                    | AD3344_REG_CONFIG_PULL_UP_EN   \
                                    | AD3344_REG_CONFIG_NOP_VALID    \
                                    | AD3344_RESERVED_VALUE)

#define INAD3344_CONFIG_AIN2_4V096  (AD3344_REG_CONFIG_OS_SINGLE     \
                                    | AD3344_REG_CONFIG_MUX_SINGLE_2 \
                                    | AD3344_REG_CONFIG_PGA_4_096V   \
                                    | AD3344_REG_CONFIG_MODE_SINGLE  \
                                    | AD3344_REG_CONFIG_DR_1000SPS   \
                                    | AD3344_REG_CONFIG_PULL_UP_EN   \
                                    | AD3344_REG_CONFIG_NOP_VALID    \
                                    | AD3344_RESERVED_VALUE)

#define INAD3344_CONFIG_AIN3_4V096  (AD3344_REG_CONFIG_OS_SINGLE     \
                                    | AD3344_REG_CONFIG_MUX_SINGLE_3 \
                                    | AD3344_REG_CONFIG_PGA_4_096V   \
                                    | AD3344_REG_CONFIG_MODE_SINGLE  \
                                    | AD3344_REG_CONFIG_DR_1000SPS   \
                                    | AD3344_REG_CONFIG_PULL_UP_EN   \
                                    | AD3344_REG_CONFIG_NOP_VALID    \
                                    | AD3344_RESERVED_VALUE)


#define CURRENT_K0                   1.07f
#define VOLTAGE_K1                   1.2f
#define VOLTAGE_K2                   1.15f
#define INAD3344_BIAS_VOLTAGE_V      5.0f

/* ADC codes measured with 0 V applied to the two voltage inputs. */
#define INAD3344_VOLTAGE1_ZERO_ADC   11033
#define INAD3344_VOLTAGE2_ZERO_ADC   9015

#define RESISTOR1                    90.0f   /* kOhm */
#define RESISTOR2                    10.0f   /* kOhm */
#define RESISTOR3                    39.0f   /* kOhm */
#define RESISTOR4                    82.0f  /* kOhm */
#define RESISTOR5                    680.0f  /* kOhm */
#define RESISTOR6                    50.0f   /* Ohm */


typedef struct
{
    int16_t adc;
    float voltage;
    float calibrated;  /* Voltage channels: V; current channel: mA. */
    float R1;
    float R2;
    float R3;
    float R4;
    float R5;
    float R6;
} INAD3344_Channel_t;

typedef struct
{
    INAD3344_Channel_t current;
    INAD3344_Channel_t voltage_1;
    INAD3344_Channel_t voltage_2;
} INAD3344_Data_t;

extern volatile INAD3344_Data_t inad3344_data;

void INAD3344_Init(void);
void INAD3344_Task(void);
void INAAD3344_RS485_Task(void);
float INAD3344_GetVoltage1Input(void);
float INAD3344_GetVoltage2Input(void);

#endif /* __APP_INAD3344_H */

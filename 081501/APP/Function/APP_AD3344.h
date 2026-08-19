#ifndef __APP_AD3344_H
#define __APP_AD3344_H


#include "HeaderFiles.h"

#define G_INA333    10.09f
#define RESISTOR    1000.0f
#define R_DEVIATION 1.1f

extern volatile uint16_t AD3344_adc;
extern volatile float AD3344_voltage;
extern volatile float AD3344_resistor;
extern volatile float PT100_temp;

/* CS2 AD3344: independent dual-channel raw sampling. */
#define APP_AD3344_CS2_CHANNEL_COUNT          2U
#define APP_AD3344_CS2_CHANNEL_0              0U
#define APP_AD3344_CS2_CHANNEL_1              1U

#define APP_AD3344_CS2_CHANNEL_0_MUX          AD3344_REG_CONFIG_MUX_SINGLE_0
#define APP_AD3344_CS2_CHANNEL_1_MUX          AD3344_REG_CONFIG_MUX_SINGLE_1

#define APP_AD3344_CS2_CONVERSION_MS          1U
#define APP_AD3344_CS2_FILTER_AVG_COUNT       4U
#define APP_AD3344_CS2_DIFF_THRESHOLD_ADC     4096L
#define APP_AD3344_CS2_SETTLE_ENABLE          1U

#define APP_AD3344_CS2_CONFIG(mux)            ((uint16_t)(                    \
                                                    AD3344_REG_CONFIG_OS_SINGLE   \
                                                  | (mux)                         \
                                                  | AD3344_REG_CONFIG_PGA_2_048V  \
                                                  | AD3344_REG_CONFIG_MODE_SINGLE \
                                                  | AD3344_REG_CONFIG_DR_1000SPS  \
                                                  | AD3344_REG_CONFIG_PULL_UP_EN  \
                                                  | AD3344_REG_CONFIG_NOP_VALID   \
                                                  | AD3344_RESERVED_VALUE))

#define APP_AD3344_CS2_CHANNEL_0_CONFIG       \
    APP_AD3344_CS2_CONFIG(APP_AD3344_CS2_CHANNEL_0_MUX)
#define APP_AD3344_CS2_CHANNEL_1_CONFIG       \
    APP_AD3344_CS2_CONFIG(APP_AD3344_CS2_CHANNEL_1_MUX)

typedef struct
{
    int16_t adc;
    float voltage;
} APP_AD3344_CS2_ChannelData_t;

typedef struct
{
    APP_AD3344_CS2_ChannelData_t channel[APP_AD3344_CS2_CHANNEL_COUNT];
} APP_AD3344_CS2_Data_t;

extern volatile APP_AD3344_CS2_Data_t app_ad3344_cs2_data;

void AD3344_task(void);
void APP_AD3344_CS2_Init(void);
void APP_AD3344_CS2_Task(void);



#endif



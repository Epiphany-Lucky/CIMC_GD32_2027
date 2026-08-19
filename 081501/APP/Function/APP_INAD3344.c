#include "APP_INAD3344.h"

volatile INAD3344_Data_t inad3344_data = {0};

#define INAD3344_CHANNEL_AIN1              1U
#define INAD3344_CHANNEL_AIN2              2U
#define INAD3344_CHANNEL_AIN3              3U
#define INAD3344_VOLTAGE1_CAL_POINT_NUM    11U
#define INAD3344_VOLTAGE2_CAL_POINT_NUM    11U
#define INAD3344_CURRENT_CAL_POINT_NUM     18U

    
typedef struct
{
    uint16_t adc;
    uint16_t input_milliunit;
} INAD3344_CalPoint_t;

/* Measured voltage_1 points from 0 V through 10 V. */
static const INAD3344_CalPoint_t inad3344_voltage1_cal_table[
    INAD3344_VOLTAGE1_CAL_POINT_NUM] =
{
    {11063U,     0U},
    {13040U,  1000U},
    {15096U,  2000U},
    {17125U,  3000U},
    {19312U,  4000U},
    {21840U,  5000U},
    {24261U,  6000U},
    {26532U,  7000U},
    {28896U,  8000U},
    {31021U,  9000U},
    {32767U, 10000U}  /* ADC full-scale saturation point. */
};

/* Measured voltage_2 points from 0 V through 10 V. */
static const INAD3344_CalPoint_t inad3344_voltage2_cal_table[
    INAD3344_VOLTAGE2_CAL_POINT_NUM] =
{
    { 9015U,     0U},
    { 9586U,  1000U},
    {10786U,  2000U},
    {13688U,  3000U},
    {15859U,  4000U},
    {17851U,  5000U},
    {19901U,  6000U},
    {21965U,  7000U},
    {24132U,  8000U},
    {26214U,  9000U},
    {28271U, 10000U}
};

/* 0 mA baseline followed by measured points from 4 mA through 20 mA. */
static const INAD3344_CalPoint_t inad3344_current_cal_table[
    INAD3344_CURRENT_CAL_POINT_NUM] =
{
    { 8581U,     0U},
    {10469U,  4000U},
    {11486U,  5000U},
    {12689U,  6000U},
    {13758U,  7000U},
    {14906U,  8000U},
    {15574U,  9000U},
    {15902U, 10000U},
    {17259U, 11000U},
    {18522U, 12000U},
    {19688U, 13000U},
    {20770U, 14000U},
    {21763U, 15000U},
    {22638U, 16000U},
    {23254U, 17000U},
    {24938U, 18000U},
    {26142U, 19000U},
    {27223U, 20000U}
};

static float inad3344_calibrate_input(
    int16_t adc,
    const INAD3344_CalPoint_t *table,
    uint8_t point_num)
{
    uint8_t index;
    uint32_t adc_code;
    uint32_t adc_low;
    uint32_t adc_delta;
    uint32_t adc_offset;
    uint32_t input_low_milliunit;
    uint32_t input_delta_milliunit;
    uint32_t input_milliunit;

    if ((table == NULL) || (point_num < 2U))
    {
        return 0.0f;
    }

    if (adc <= (int16_t)table[0].adc)
    {
        return (float)table[0].input_milliunit / 1000.0f;
    }

    adc_code = (uint32_t)adc;
    for (index = 1U; index < point_num; index++)
    {
        if (adc_code <= table[index].adc)
        {
            adc_low = table[index - 1U].adc;
            adc_delta = table[index].adc - adc_low;
            if (adc_delta == 0U)
            {
                return (float)table[index].input_milliunit / 1000.0f;
            }

            adc_offset = adc_code - adc_low;
            input_low_milliunit = table[index - 1U].input_milliunit;
            input_delta_milliunit =
                table[index].input_milliunit - input_low_milliunit;
            input_milliunit = input_low_milliunit +
                (adc_offset * input_delta_milliunit + adc_delta / 2U) /
                adc_delta;
            return (float)input_milliunit / 1000.0f;
        }
    }

    return (float)table[point_num - 1U].input_milliunit / 1000.0f;
}

static void inad3344_init_current_channel(
    volatile INAD3344_Channel_t *channel)
{
    channel->R1 = 0.0f;
    channel->R2 = 0.0f;
    channel->R3 = RESISTOR3;
    channel->R4 = RESISTOR4;
    channel->R5 = RESISTOR5;
    channel->R6 = RESISTOR6;
}

static void inad3344_init_voltage_channel(
    volatile INAD3344_Channel_t *channel)
{
    channel->R1 = RESISTOR1;
    channel->R2 = RESISTOR2;
    channel->R3 = RESISTOR3;
    channel->R4 = RESISTOR4;
    channel->R5 = RESISTOR5;
    channel->R6 = 0.0f;
}

typedef struct
{
    int32_t sum;
    int16_t samples[INAD3344_FILTER_AVG_COUNT];
    int16_t last_accepted;
    uint8_t count;
    uint8_t index;
    uint8_t initialized;
    uint8_t diff_rejected;
} INAD3344_FilterState_t;

static uint8_t inad3344_channel;
static uint8_t inad3344_settle_pending;
static uint32_t inad3344_last_ms;
static INAD3344_FilterState_t inad3344_filter[3];

static uint16_t inad3344_config(uint8_t channel)
{
    switch (channel)
    {
    case INAD3344_CHANNEL_AIN1:
        return INAD3344_CONFIG_AIN1_4V096;

    case INAD3344_CHANNEL_AIN2:
        return INAD3344_CONFIG_AIN2_4V096;

    default:
        return INAD3344_CONFIG_AIN3_4V096;
    }
}

static uint8_t inad3344_next_channel(uint8_t channel)
{
    if (channel == INAD3344_CHANNEL_AIN1)
    {
        return INAD3344_CHANNEL_AIN2;
    }

    if (channel == INAD3344_CHANNEL_AIN2)
    {
        return INAD3344_CHANNEL_AIN3;
    }

    return INAD3344_CHANNEL_AIN1;
}

static uint8_t inad3344_filter_sample(uint8_t channel,
                                      int16_t sample,
                                      int16_t *filtered)
{
#if (INAD3344_FILTER_ENABLE == 0U)
    (void)channel;
    *filtered = sample;
    return 1U;
#else
    INAD3344_FilterState_t *state;
    int32_t diff;

    if ((channel < INAD3344_CHANNEL_AIN1) ||
        (channel > INAD3344_CHANNEL_AIN3))
    {
        return 0U;
    }

    state = &inad3344_filter[channel - INAD3344_CHANNEL_AIN1];
    if (state->initialized != 0U)
    {
        diff = (int32_t)sample - (int32_t)state->last_accepted;
        if (diff < 0)
        {
            diff = -diff;
        }

        if ((diff > INAD3344_DIFF_THRESHOLD_ADC) &&
            (state->diff_rejected == 0U))
        {
            state->diff_rejected = 1U;
            return 0U;
        }
    }

    state->diff_rejected = 0U;
    state->last_accepted = sample;
    if (state->count < INAD3344_FILTER_AVG_COUNT)
    {
        state->samples[state->count] = sample;
        state->sum += sample;
        state->count++;
    }
    else
    {
        state->sum -= state->samples[state->index];
        state->samples[state->index] = sample;
        state->sum += sample;
        state->index++;
        if (state->index >= INAD3344_FILTER_AVG_COUNT)
        {
            state->index = 0U;
        }
    }

    state->initialized = 1U;
    *filtered = (int16_t)(state->sum / (int32_t)state->count);
    return 1U;
#endif
}

static void inad3344_store(uint8_t channel, int16_t adc)
{
    int16_t filtered_adc;
    float voltage;

    if (inad3344_filter_sample(channel, adc, &filtered_adc) == 0U)
    {
        return;
    }

    voltage = (float)filtered_adc * INAD3344_LSB_4V096;
    switch (channel)
    {
    case INAD3344_CHANNEL_AIN1:
        inad3344_data.current.adc = filtered_adc;
        inad3344_data.current.voltage = voltage;
        inad3344_data.current.calibrated =
            inad3344_calibrate_input(filtered_adc,
                                     inad3344_current_cal_table,
                                     INAD3344_CURRENT_CAL_POINT_NUM);
        break;

    case INAD3344_CHANNEL_AIN2:
        inad3344_data.voltage_1.adc = filtered_adc;
        inad3344_data.voltage_1.voltage = voltage;
        inad3344_data.voltage_1.calibrated =
            inad3344_calibrate_input(filtered_adc,
                                     inad3344_voltage1_cal_table,
                                     INAD3344_VOLTAGE1_CAL_POINT_NUM);
        break;

    default:
        inad3344_data.voltage_2.adc = filtered_adc;
        inad3344_data.voltage_2.voltage = voltage;
        inad3344_data.voltage_2.calibrated =
            inad3344_calibrate_input(filtered_adc,
                                     inad3344_voltage2_cal_table,
                                     INAD3344_VOLTAGE2_CAL_POINT_NUM);
        break;
    }
}

float INAD3344_GetVoltage1Input(void)
{
    return inad3344_data.voltage_1.calibrated;
}

float INAD3344_GetVoltage2Input(void)
{
    return inad3344_data.voltage_2.calibrated;
}

/* PA6 is both SPI0 MISO and DOUT/DRDY for the selected converter. */
static uint8_t inad3344_txrx_if_ready(uint16_t config, int16_t *adc)
{
    uint16_t data;

    AD3344_CS_ALL_HIGH();
    AD3344_CS1_LOW();
    if (gpio_input_bit_get(AD3344_SPI_GPIO_PORT,
                           AD3344_SPI_MISO_PIN) != RESET)
    {
        AD3344_CS1_HIGH();
        return 0U;
    }

    data = ad3344_spi_txrx16bit(config);
    AD3344_CS1_HIGH();
    *adc = (int16_t)data;
    return 1U;
}

void INAD3344_Init(void)
{
    memset(inad3344_filter, 0, sizeof(inad3344_filter));
    inad3344_init_current_channel(&inad3344_data.current);
    inad3344_init_voltage_channel(&inad3344_data.voltage_1);
    inad3344_init_voltage_channel(&inad3344_data.voltage_2);
    AD3344_CS_ALL_HIGH();
    AD3344_CS1_LOW();
    (void)ad3344_spi_txrx16bit(INAD3344_CONFIG_AIN1_4V096);
    AD3344_CS1_HIGH();

    inad3344_channel = INAD3344_CHANNEL_AIN1;
    inad3344_settle_pending = 0U;
    inad3344_last_ms = get_system_ms();
}

void INAD3344_Task(void)
{
    int16_t adc;
    uint8_t next_channel;
    uint32_t now_ms = get_system_ms();

    if ((uint32_t)(now_ms - inad3344_last_ms) < INAD3344_CONVERSION_MS)
    {
        return;
    }

#if (INAD3344_SETTLE_ENABLE != 0U)
    if (inad3344_settle_pending != 0U)
    {
        if (inad3344_txrx_if_ready(inad3344_config(inad3344_channel),
                                   &adc) == 0U)
        {
            return;
        }

        inad3344_settle_pending = 0U;
        inad3344_last_ms = now_ms;
        return;
    }
#endif

    next_channel = inad3344_next_channel(inad3344_channel);
    if (inad3344_txrx_if_ready(inad3344_config(next_channel), &adc) == 0U)
    {
        return;
    }

    inad3344_store(inad3344_channel, adc);
    inad3344_channel = next_channel;
#if (INAD3344_SETTLE_ENABLE != 0U)
    inad3344_settle_pending = 1U;
#else
    inad3344_settle_pending = 0U;
#endif
    inad3344_last_ms = now_ms;
}

void INAAD3344_RS485_Task(void)
{
    my_printf(USART0,
              "INAAD3344: current ADC=%d, VADC=%.3fV, IIN=%.3fmA\r\n",
              inad3344_data.current.adc,
              inad3344_data.current.voltage,
              inad3344_data.current.calibrated);
    my_printf(USART0,
              "INAAD3344: voltage_1 ADC=%d, VADC=%.3fV, VIN=%.3fV\r\n",
              inad3344_data.voltage_1.adc,
              inad3344_data.voltage_1.voltage,
              inad3344_data.voltage_1.calibrated);
    my_printf(USART0,
              "INAAD3344: voltage_2 ADC=%d, VADC=%.3fV, VIN=%.3fV\r\n",
              inad3344_data.voltage_2.adc,
              inad3344_data.voltage_2.voltage,
              inad3344_data.voltage_2.calibrated);
}

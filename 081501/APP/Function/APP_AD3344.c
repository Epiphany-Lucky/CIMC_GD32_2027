#include "APP_AD3344.h"
#include <math.h>

volatile uint16_t AD3344_adc = 0;
volatile float AD3344_voltage = 0.0f;
volatile float AD3344_resistor = 0.0f;
volatile float PT100_temp = 0.0f;

static float AD3344_R_GET(float voltage)
{
	float R_get = voltage / G_INA333 * RESISTOR;
	return R_get;
}



/* ===================== PT100 电阻 -> 温度 (IEC 60751) =====================
 * Callendar-Van Dusen 方程, PT100 标准系数, alpha = 0.00385055:
 *   T >= 0C : R = R0*(1 + A*T + B*T^2)
 *   T <  0C : R = R0*(1 + A*T + B*T^2 + C*(T-100)*T^3)
 * 已知 R 求 T:
 *   T >= 0C 段二次方程闭式解 (用有理化形式, 避免 -A 与 sqrt 相减的精度损失);
 *   T <  0C 段加 C 项后无闭式解, 以闭式解为初值做牛顿迭代修正.
 * 入参 R 单位欧姆, 返回摄氏度.
 *   校验: R=154.0 -> 141.11C, R=80.6 -> -49.26C */
static float PT100_R_TO_TEMP(float R)
{
	const float R0 = 100.0f;
	const float A  = 3.9083e-3f;
	const float B  = -5.775e-7f;
	const float C  = -4.183e-12f;   /* 仅 T < 0C 时使用 */

	float disc = A * A - 4.0f * B * (1.0f - R / R0);
	float T;

	if (disc < 0.0f) {
		disc = 0.0f;   //数值兜底, 防止超量程时 sqrt 负数
	}

	// T >= 0C 的闭式解, 有理化为 2*(R/R0-1)/(A + sqrt(disc)),分母为两正数相加, 避免 (-A + sqrt) 的灾难性相消
	T = 2.0f * (R / R0 - 1.0f) / (A + sqrtf(disc));

	if (R < R0) 
		{
		//T < 0C: 加上 C 项, 牛顿迭代修正 (6 次足够收敛到 <0.001C) 
		uint8_t i;
		for (i = 0; i < 6; i++) 
			{
			float t2 = T * T;
			float t3 = t2 * T;
			/* f(T)  = R0*(1 + A*T + B*T^2 + C*(T-100)*T^3) - R */
			float f  = R0 * (1.0f + A * T + B * t2 + C * (T - 100.0f) * t3) - R;
			/* f'(T) = R0*(A + 2*B*T + C*(4*T^3 - 300*T^2)) */
			float df = R0 * (A + 2.0f * B * T + C * (4.0f * t3 - 300.0f * t2));
			T -= f / df;
		}
	}

	return T;
}

void AD3344_task(void)
{
	//最简单方式: 直接读取一次原始转换码, 不做任何滤波
	int16_t code = (int16_t)ad3344_read_conv();

	AD3344_adc      = (uint16_t)code;
	AD3344_voltage  = AD3344_CODE_TO_VOLT(code);
	AD3344_resistor = AD3344_R_GET(AD3344_voltage) - R_DEVIATION;
	PT100_temp      = PT100_R_TO_TEMP(AD3344_resistor);

//	RS485_Printf("ADC: %d\n", (int16_t)AD3344_adc);
//	RS485_Printf("AD3344_voltage: %.3f\n", AD3344_voltage);
//	RS485_Printf("AD3344_resistor: %.3f\n", AD3344_resistor);
//	RS485_Printf("PT100_temp: %.3f\n", PT100_temp);
}

/* ===================== CS2 AD3344 dual-channel sampling =====================
 * This state machine is independent from AD3344_task(), which remains the
 * original CS0 PT100 acquisition task.
 */

volatile APP_AD3344_CS2_Data_t app_ad3344_cs2_data = {0};

typedef struct
{
    int32_t sum;
    int16_t samples[APP_AD3344_CS2_FILTER_AVG_COUNT];
    int16_t last_accepted;
    uint8_t count;
    uint8_t index;
    uint8_t initialized;
    uint8_t diff_rejected;
} APP_AD3344_CS2_FilterState_t;

static uint8_t app_ad3344_cs2_channel;
static uint8_t app_ad3344_cs2_settle_pending;
static uint32_t app_ad3344_cs2_last_ms;
static APP_AD3344_CS2_FilterState_t
    app_ad3344_cs2_filter[APP_AD3344_CS2_CHANNEL_COUNT];

static uint16_t app_ad3344_cs2_config(uint8_t channel)
{
    if (channel == APP_AD3344_CS2_CHANNEL_0)
    {
        return APP_AD3344_CS2_CHANNEL_0_CONFIG;
    }

    return APP_AD3344_CS2_CHANNEL_1_CONFIG;
}

static uint8_t app_ad3344_cs2_next_channel(uint8_t channel)
{
    if (channel == APP_AD3344_CS2_CHANNEL_0)
    {
        return APP_AD3344_CS2_CHANNEL_1;
    }

    return APP_AD3344_CS2_CHANNEL_0;
}

static uint8_t app_ad3344_cs2_filter_sample(uint8_t channel,
                                             int16_t sample,
                                             int16_t *filtered)
{
    APP_AD3344_CS2_FilterState_t *state;
    int32_t diff;

    if ((channel >= APP_AD3344_CS2_CHANNEL_COUNT) || (filtered == NULL))
    {
        return 0U;
    }

    state = &app_ad3344_cs2_filter[channel];
    if (state->initialized != 0U)
    {
        diff = (int32_t)sample - (int32_t)state->last_accepted;
        if (diff < 0)
        {
            diff = -diff;
        }

        if ((diff > APP_AD3344_CS2_DIFF_THRESHOLD_ADC) &&
            (state->diff_rejected == 0U))
        {
            state->diff_rejected = 1U;
            return 0U;
        }
    }

    state->diff_rejected = 0U;
    state->last_accepted = sample;
    if (state->count < APP_AD3344_CS2_FILTER_AVG_COUNT)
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
        if (state->index >= APP_AD3344_CS2_FILTER_AVG_COUNT)
        {
            state->index = 0U;
        }
    }

    state->initialized = 1U;
    *filtered = (int16_t)(state->sum / (int32_t)state->count);
    return 1U;
}

static void app_ad3344_cs2_store(uint8_t channel, int16_t adc)
{
    int16_t filtered_adc;

    if (app_ad3344_cs2_filter_sample(channel, adc, &filtered_adc) == 0U)
    {
        return;
    }

    app_ad3344_cs2_data.channel[channel].adc = filtered_adc;
    app_ad3344_cs2_data.channel[channel].voltage =
        AD3344_CODE_TO_VOLT(filtered_adc);
}

static uint8_t app_ad3344_cs2_txrx_if_ready(uint16_t config, int16_t *adc)
{
    uint16_t data;

    AD3344_CS_ALL_HIGH();
    AD3344_CS2_LOW();
    if (gpio_input_bit_get(AD3344_SPI_GPIO_PORT,
                           AD3344_SPI_MISO_PIN) != RESET)
    {
        AD3344_CS2_HIGH();
        return 0U;
    }

    data = ad3344_spi_txrx16bit(config);
    AD3344_CS2_HIGH();
    *adc = (int16_t)data;
    return 1U;
}

void APP_AD3344_CS2_Init(void)
{
    memset(app_ad3344_cs2_filter, 0, sizeof(app_ad3344_cs2_filter));
    memset((void *)&app_ad3344_cs2_data, 0, sizeof(app_ad3344_cs2_data));

    AD3344_CS_ALL_HIGH();
    AD3344_CS2_LOW();
    (void)ad3344_spi_txrx16bit(APP_AD3344_CS2_CHANNEL_0_CONFIG);
    AD3344_CS2_HIGH();

    app_ad3344_cs2_channel = APP_AD3344_CS2_CHANNEL_0;
    app_ad3344_cs2_settle_pending = 0U;
    app_ad3344_cs2_last_ms = get_system_ms();
}

void APP_AD3344_CS2_Task(void)
{
    int16_t adc;
    uint8_t next_channel;
    uint32_t now_ms = get_system_ms();

    if ((uint32_t)(now_ms - app_ad3344_cs2_last_ms) <
        APP_AD3344_CS2_CONVERSION_MS)
    {
        return;
    }

#if (APP_AD3344_CS2_SETTLE_ENABLE != 0U)
    if (app_ad3344_cs2_settle_pending != 0U)
    {
        if (app_ad3344_cs2_txrx_if_ready(
                app_ad3344_cs2_config(app_ad3344_cs2_channel), &adc) == 0U)
        {
            return;
        }

        app_ad3344_cs2_settle_pending = 0U;
        app_ad3344_cs2_last_ms = now_ms;
        return;
    }
#endif

    next_channel = app_ad3344_cs2_next_channel(app_ad3344_cs2_channel);
    if (app_ad3344_cs2_txrx_if_ready(app_ad3344_cs2_config(next_channel),
                                     &adc) == 0U)
    {
        return;
    }

    app_ad3344_cs2_store(app_ad3344_cs2_channel, adc);
    app_ad3344_cs2_channel = next_channel;
#if (APP_AD3344_CS2_SETTLE_ENABLE != 0U)
    app_ad3344_cs2_settle_pending = 1U;
#else
    app_ad3344_cs2_settle_pending = 0U;
#endif
    app_ad3344_cs2_last_ms = now_ms;
}

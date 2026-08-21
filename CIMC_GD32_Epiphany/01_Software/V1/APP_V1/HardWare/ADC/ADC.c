#include "ADC.h"

#define ADC_PC0_DMA             DMA1
#define ADC_PC0_DMA_CHANNEL     DMA_CH0
#define ADC_PC0_DMA_SUBPERI     DMA_SUBPERI0

#define DAC_READBACK_DMA             DMA1
#define DAC_READBACK_DMA_CHANNEL     DMA_CH2
#define DAC_READBACK_DMA_SUBPERI     DMA_SUBPERI1

/* 当前系统为 240 MHz，APB1 为 AHB/4，TIMER3 时钟为 120 MHz。 */
#define ADC_SAMPLE_TIMER_PRESCALER    120U
#define ADC_SAMPLE_TIMER_PERIOD       1000U
#define ADC_SAMPLE_TIMER_PULSE        500U

static volatile uint16_t s_adc_pc0_value;
static volatile uint16_t s_dac_readback_value;

static void adc_dma_channel_init(uint32_t adc_periph,
                                  dma_channel_enum dma_channel,
                                  dma_subperipheral_enum dma_subperipheral,
                                  uint32_t memory_address)
{
    dma_single_data_parameter_struct dma_init;

    dma_deinit(DMA1, dma_channel);
    dma_single_data_para_struct_init(&dma_init);

    dma_init.periph_addr         = (uint32_t)&ADC_RDATA(adc_periph);
    dma_init.periph_inc          = DMA_PERIPH_INCREASE_DISABLE;
    dma_init.memory0_addr        = memory_address;
    dma_init.memory_inc          = DMA_MEMORY_INCREASE_DISABLE;
    dma_init.periph_memory_width = DMA_PERIPH_WIDTH_16BIT;
    dma_init.circular_mode       = DMA_CIRCULAR_MODE_ENABLE;
    dma_init.direction           = DMA_PERIPH_TO_MEMORY;
    dma_init.number              = 1U;
    dma_init.priority            = DMA_PRIORITY_HIGH;

    dma_single_data_mode_init(DMA1, dma_channel, &dma_init);
    dma_channel_subperipheral_select(DMA1, dma_channel, dma_subperipheral);
}

static void adc_peripheral_init(uint32_t adc_periph, uint8_t channel)
{
    adc_special_function_config(adc_periph, ADC_CONTINUOUS_MODE, DISABLE);
    adc_resolution_config(adc_periph, ADC_RESOLUTION_12B);
    adc_data_alignment_config(adc_periph, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(adc_periph, ADC_ROUTINE_CHANNEL, 1U);
    adc_routine_channel_config(adc_periph,
                               0U,
                               channel,
                               ADC_SAMPLETIME_144);
    adc_external_trigger_source_config(adc_periph,
                                       ADC_ROUTINE_CHANNEL,
                                       ADC_EXTTRIG_ROUTINE_T3_CH3);
    adc_external_trigger_config(adc_periph,
                                ADC_ROUTINE_CHANNEL,
                                EXTERNAL_TRIGGER_RISING);
    adc_dma_request_after_last_enable(adc_periph);
    adc_dma_mode_enable(adc_periph);
}

static void adc_timer3_trigger_init(void)
{
    timer_parameter_struct timer_parameter;
    timer_oc_parameter_struct output_compare_init;

    rcu_periph_clock_enable(RCU_TIMER3);
    timer_deinit(TIMER3);

    timer_struct_para_init(&timer_parameter);
    timer_parameter.prescaler         = ADC_SAMPLE_TIMER_PRESCALER - 1U;
    timer_parameter.alignedmode       = TIMER_COUNTER_EDGE;
    timer_parameter.counterdirection  = TIMER_COUNTER_UP;
    timer_parameter.period            = ADC_SAMPLE_TIMER_PERIOD - 1U;
    timer_parameter.clockdivision     = TIMER_CKDIV_DIV1;
    timer_parameter.repetitioncounter = 0U;
    timer_init(TIMER3, &timer_parameter);

    timer_channel_output_struct_para_init(&output_compare_init);
    output_compare_init.outputstate  = TIMER_CCX_ENABLE;
    output_compare_init.outputnstate = TIMER_CCXN_DISABLE;
    output_compare_init.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    output_compare_init.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    output_compare_init.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    output_compare_init.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(TIMER3, TIMER_CH_3, &output_compare_init);
    timer_channel_output_pulse_value_config(TIMER3,
                                            TIMER_CH_3,
                                            ADC_SAMPLE_TIMER_PULSE - 1U);
    timer_channel_output_mode_config(TIMER3,
                                     TIMER_CH_3,
                                     TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER3,
                                       TIMER_CH_3,
                                       TIMER_OC_SHADOW_DISABLE);
}

void ADC_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_ADC0);
    rcu_periph_clock_enable(RCU_ADC1);
    rcu_periph_clock_enable(RCU_DMA1);

    gpio_mode_set(GPIOC,
                  GPIO_MODE_ANALOG,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_0 | GPIO_PIN_1);

    adc_clock_config(ADC_ADCCK_PCLK2_DIV8);
    adc_sync_mode_config(ADC_SYNC_MODE_INDEPENDENT);

    adc_dma_channel_init(ADC0,
                         ADC_PC0_DMA_CHANNEL,
                         ADC_PC0_DMA_SUBPERI,
                         (uint32_t)&s_adc_pc0_value);
    /* PC1 只用于将 PA4 DAC 输出外接回采，不是板载 ADC 接口。 */
    adc_dma_channel_init(ADC1,
                         DAC_READBACK_DMA_CHANNEL,
                         DAC_READBACK_DMA_SUBPERI,
                         (uint32_t)&s_dac_readback_value);

    adc_peripheral_init(ADC0, ADC_CHANNEL_10);
    adc_peripheral_init(ADC1, ADC_CHANNEL_11);

    dma_channel_enable(ADC_PC0_DMA, ADC_PC0_DMA_CHANNEL);
    dma_channel_enable(DAC_READBACK_DMA, DAC_READBACK_DMA_CHANNEL);

    adc_enable(ADC0);
    adc_calibration_enable(ADC0);
    adc_enable(ADC1);
    adc_calibration_enable(ADC1);

    adc_timer3_trigger_init();
    timer_enable(TIMER3);
}

void ADC_Sampling_Init(void)
{
    ADC_Init();
}

uint16_t ADC_GetPC0Value(void)
{
    return s_adc_pc0_value;
}

uint16_t ADC_GetDACReadbackValue(void)
{
    return s_dac_readback_value;
}

#include "ADC.h"


 uint16_t adc_value = 0;


//使用定时器3+DMA+ADC实现1ms采样 更新adc_value
void ADC_DMA_Init(void)
{
    dma_single_data_parameter_struct dma_init;

    //打开 GPIOC、ADC0、DMA1 的时钟
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_ADC0);
    rcu_periph_clock_enable(RCU_DMA1);

    //PC0 配置为模拟输入
    gpio_mode_set(GPIOC, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_0);

    //配置 ADC 时钟
    adc_clock_config(ADC_ADCCK_PCLK2_DIV8);

    //配置 DMA1_CH0
    dma_deinit(DMA1, DMA_CH0);
    dma_single_data_para_struct_init(&dma_init);

    dma_init.periph_addr         = (uint32_t)(&ADC_RDATA(ADC0));
    dma_init.periph_inc          = DMA_PERIPH_INCREASE_DISABLE;
    dma_init.memory0_addr        = (uint32_t)&adc_value;
    dma_init.memory_inc          = DMA_MEMORY_INCREASE_DISABLE;
    dma_init.periph_memory_width = DMA_PERIPH_WIDTH_16BIT;
    dma_init.circular_mode       = DMA_CIRCULAR_MODE_ENABLE;
    dma_init.direction           = DMA_PERIPH_TO_MEMORY;
    dma_init.number              = 1;
    dma_init.priority            = DMA_PRIORITY_HIGH;

    dma_single_data_mode_init(DMA1, DMA_CH0, &dma_init);

    //ADC0 对应 DMA1_CH0 的 SUB0
    dma_channel_subperipheral_select(DMA1, DMA_CH0, DMA_SUBPERI0);

    //配置 ADC0
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);
    adc_resolution_config(ADC0, ADC_RESOLUTION_12B);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);

    //只测一个常规通道
    adc_channel_length_config(ADC0, ADC_ROUTINE_CHANNEL, 1);

    //这个通道就是 PC0，也就是板载 VR1
    adc_routine_channel_config(
        ADC0,
        0,
        ADC_CHANNEL_10,
        ADC_SAMPLETIME_144
    );

    //TIMER3 CH3 上升沿触发
    adc_external_trigger_source_config(ADC0, ADC_ROUTINE_CHANNEL,
                                       ADC_EXTTRIG_ROUTINE_T3_CH3);
    adc_external_trigger_config(ADC0, ADC_ROUTINE_CHANNEL,
                                EXTERNAL_TRIGGER_RISING);

    //使能 ADC 的 DMA 请求
    adc_dma_request_after_last_enable(ADC0);
    adc_dma_mode_enable(ADC0);

    //先打开 DMA 通道
    dma_channel_enable(DMA1, DMA_CH0);

    //再打开 ADC 并校准
    adc_enable(ADC0);
    adc_calibration_enable(ADC0);
}



//TIMER3 CH3 1ms 周期触发 ADC
static void TIMER3_Trigger_Init(void)
{
    timer_parameter_struct    tim_init;
    timer_oc_parameter_struct oc_init;

    rcu_periph_clock_enable(RCU_TIMER3);
    timer_deinit(TIMER3);

    timer_struct_para_init(&tim_init);
    tim_init.prescaler         = 120 - 1;
    tim_init.alignedmode       = TIMER_COUNTER_EDGE;
    tim_init.counterdirection  = TIMER_COUNTER_UP;
    tim_init.period            = 1000 - 1;
    tim_init.clockdivision     = TIMER_CKDIV_DIV1;
    tim_init.repetitioncounter = 0;
    timer_init(TIMER3, &tim_init);

    timer_channel_output_struct_para_init(&oc_init);
    oc_init.outputstate  = TIMER_CCX_ENABLE;
    oc_init.outputnstate = TIMER_CCXN_DISABLE;
    oc_init.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    oc_init.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    oc_init.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    oc_init.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(TIMER3, TIMER_CH_3, &oc_init);

    timer_channel_output_pulse_value_config(TIMER3, TIMER_CH_3, 500 - 1);
    timer_channel_output_mode_config(TIMER3, TIMER_CH_3, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER3, TIMER_CH_3, TIMER_OC_SHADOW_DISABLE);

    timer_enable(TIMER3);
}

void ADC_Sampling_Init(void)
{
    ADC_DMA_Init();
    ADC_PC1_Init();
    TIMER3_Trigger_Init();
}

/* ================== DAC ================== */

#include <math.h>


uint32_t period_ms = 10U;



//DAC_OUT0  PA4
void DAC_PA4_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_DAC);

    gpio_mode_set(GPIOA, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_4);

    dac_trigger_disable(DAC0, DAC_OUT0);
    dac_output_buffer_enable(DAC0, DAC_OUT0);
    dac_enable(DAC0, DAC_OUT0);

    dac_data_set(DAC0, DAC_OUT0, DAC_ALIGN_12B_R, 0);
}


/* ================== ADC1 PC1 ================== */

 uint16_t adc_pc1_value = 0;

void ADC_PC1_Init(void)
{
    dma_single_data_parameter_struct dma_init;

    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_ADC1);
    rcu_periph_clock_enable(RCU_DMA1);

    gpio_mode_set(GPIOC, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_1);

    adc_clock_config(ADC_ADCCK_PCLK2_DIV8);

    dma_deinit(DMA1, DMA_CH2);
    dma_single_data_para_struct_init(&dma_init);
    dma_init.periph_addr         = (uint32_t)(&ADC_RDATA(ADC1));
    dma_init.periph_inc          = DMA_PERIPH_INCREASE_DISABLE;
    dma_init.memory0_addr        = (uint32_t)&adc_pc1_value;
    dma_init.memory_inc          = DMA_MEMORY_INCREASE_DISABLE;
    dma_init.periph_memory_width = DMA_PERIPH_WIDTH_16BIT;
    dma_init.circular_mode       = DMA_CIRCULAR_MODE_ENABLE;
    dma_init.direction           = DMA_PERIPH_TO_MEMORY;
    dma_init.number              = 1;
    dma_init.priority            = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(DMA1, DMA_CH2, &dma_init);
    dma_channel_subperipheral_select(DMA1, DMA_CH2, DMA_SUBPERI1);

    adc_special_function_config(ADC1, ADC_CONTINUOUS_MODE, DISABLE);
    adc_resolution_config(ADC1, ADC_RESOLUTION_12B);
    adc_data_alignment_config(ADC1, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC1, ADC_ROUTINE_CHANNEL, 1);
    adc_routine_channel_config(ADC1, 0, ADC_CHANNEL_11, ADC_SAMPLETIME_144);

    adc_external_trigger_source_config(ADC1, ADC_ROUTINE_CHANNEL,
                                       ADC_EXTTRIG_ROUTINE_T3_CH3);
    adc_external_trigger_config(ADC1, ADC_ROUTINE_CHANNEL,
                                EXTERNAL_TRIGGER_RISING);

    adc_dma_request_after_last_enable(ADC1);
    adc_dma_mode_enable(ADC1);

    dma_channel_enable(DMA1, DMA_CH2);

    adc_enable(ADC1);
    adc_calibration_enable(ADC1);
}




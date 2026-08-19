#include "APP_ADDA.h"

#define ADC_REFERENCE_VOLTAGE  3.3f
#define ADC_12BIT_MAX_VALUE    4095.0f

//ADC-滑动变阻器
float v_real=0;

void ADC_PC0_Task(void)
{
		float v_real = adc_value * ADC_REFERENCE_VOLTAGE / ADC_12BIT_MAX_VALUE;
		
}



//DAC输出（PA4）
void DAC_PA4_SetValue(uint16_t value)
{
    if (value > 4095) 
		{
        value = 4095;
    }

    dac_data_set(DAC0, DAC_OUT0, DAC_ALIGN_12B_R, value);
}


//DAC的测量任务(PC1)
void ADC_PC1_Task(void)
{
    uint32_t pc1_mv = (uint32_t)adc_pc1_value* 3300 / 4095;
		RS485_Printf( "PC1=%u PC1_real=%lu\r\n", adc_pc1_value, pc1_mv);
}


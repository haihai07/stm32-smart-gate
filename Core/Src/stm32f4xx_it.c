#include "main.h"
#include "stm32f4xx_it.h"
#include "tim.h"

#include "touch_key.h"
#include "ultrasonic.h"
#include "smg.h"

void NMI_Handler(void)
{
	while (1)
	{
	}
}

void HardFault_Handler(void)
{
	while (1)
	{
	}
}

void MemManage_Handler(void)
{
	while (1)
	{
	}
}

void BusFault_Handler(void)
{
	while (1)
	{
	}
}

void UsageFault_Handler(void)
{
	while (1)
	{
	}
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
	HAL_IncTick();

	Touch_Key_Scan();

	static uint8_t num = 0;

	num++;
	if(num >= 5)
	{
		Smg_Scan();
	}
}

void EXTI2_IRQHandler(void)
{
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2);
}

void TIM1_UP_TIM10_IRQHandler(void)
{
	HAL_TIM_IRQHandler(&htim1);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == GPIO_PIN_2)
	{
		if(HAL_GPIO_ReadPin(ECHO.GPIOx, ECHO.GPIO_Pin) == GPIO_PIN_SET)
		{
			__HAL_TIM_SET_COUNTER(&htim1, 0);
			HAL_TIM_Base_Start(&htim1);
		}
		else
		{
			HAL_TIM_Base_Stop(&htim1);
			uint16_t num = __HAL_TIM_GET_COUNTER(&htim1);
			if(num >= 30000)
			{
				ultrasonic_data.state = false;
			}
			else
			{
				ultrasonic_data.state = true;
				ultrasonic_data.distance = (float)num * 0.034f / 2.0f;
			}
		}
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim == &htim1)
	{
		ultrasonic_data.state = false;
		HAL_TIM_Base_Stop(&htim1);
	}
}



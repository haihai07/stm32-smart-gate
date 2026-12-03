#include "ultrasonic.h"
#include "core.h"

GPIO_Struct TRIG, ECHO;
Ultrasonic_Struct ultrasonic_data;

void Ultrasonic_Init(void)
{
	TRIG.GPIOx = GPIOC; TRIG.GPIO_Pin = GPIO_PIN_11;
	ECHO.GPIOx = GPIOG; ECHO.GPIO_Pin = GPIO_PIN_2;

	GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();

    GPIO_InitStruct.Pin = TRIG.GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(TRIG.GPIOx, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = ECHO.GPIO_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(ECHO.GPIOx, &GPIO_InitStruct);

	HAL_NVIC_SetPriority(EXTI2_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(EXTI2_IRQn);

	HAL_GPIO_WritePin(TRIG.GPIOx, TRIG.GPIO_Pin, GPIO_PIN_RESET);
}

void Ultrasonic_Send(void)
{
	HAL_GPIO_WritePin(TRIG.GPIOx, TRIG.GPIO_Pin, GPIO_PIN_SET);
	Soft_Delay_Us(50);
	HAL_GPIO_WritePin(TRIG.GPIOx, TRIG.GPIO_Pin, GPIO_PIN_RESET);
}




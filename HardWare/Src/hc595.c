#include "hc595.h"
#include "gpio.h"
#include "core.h"

GPIO_Struct Di_Pin, Rck_Pin, Sck_Pin, En_Pin;

void Hc595_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	Di_Pin.GPIOx = GPIOF;
	Di_Pin.GPIO_Pin = GPIO_PIN_15;
	Rck_Pin.GPIOx = GPIOD;
	Rck_Pin.GPIO_Pin = GPIO_PIN_14;
	Sck_Pin.GPIOx = GPIOD;
	Sck_Pin.GPIO_Pin = GPIO_PIN_15;
	En_Pin.GPIOx = GPIOD;
	En_Pin.GPIO_Pin = GPIO_PIN_12;

	__HAL_RCC_GPIOF_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();

	GPIO_InitStruct.Pin = Di_Pin.GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(Di_Pin.GPIOx, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = Rck_Pin.GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(Rck_Pin.GPIOx, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = Sck_Pin.GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(Sck_Pin.GPIOx, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = En_Pin.GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(En_Pin.GPIOx, &GPIO_InitStruct);

	HAL_GPIO_WritePin(Di_Pin.GPIOx, Di_Pin.GPIO_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(Rck_Pin.GPIOx, Rck_Pin.GPIO_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(Sck_Pin.GPIOx, Sck_Pin.GPIO_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(En_Pin.GPIOx, Sck_Pin.GPIO_Pin, GPIO_PIN_RESET);

	Hc595_Out(0x00);
}

void Hc595_Out(uint8_t num)
{
	for (uint8_t i = 0; i < 8; i ++)
	{
		if (num & 0x80)
		{
			HAL_GPIO_WritePin(Di_Pin.GPIOx, Di_Pin.GPIO_Pin, GPIO_PIN_SET);
		}
		else
		{
			HAL_GPIO_WritePin(Di_Pin.GPIOx, Di_Pin.GPIO_Pin, GPIO_PIN_RESET);
		}
	
		HAL_GPIO_WritePin(Sck_Pin.GPIOx, Sck_Pin.GPIO_Pin, GPIO_PIN_RESET);
		Soft_Delay_Us(2);
		HAL_GPIO_WritePin(Sck_Pin.GPIOx, Sck_Pin.GPIO_Pin, GPIO_PIN_SET);
		Soft_Delay_Us(2);
		
		num <<= 1;
	}

	HAL_GPIO_WritePin(Rck_Pin.GPIOx, Rck_Pin.GPIO_Pin, GPIO_PIN_RESET);
	Soft_Delay_Us(2);
	HAL_GPIO_WritePin(Rck_Pin.GPIOx, Rck_Pin.GPIO_Pin, GPIO_PIN_SET);
	Soft_Delay_Us(2);
}




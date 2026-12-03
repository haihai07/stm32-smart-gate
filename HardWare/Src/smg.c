#include "smg.h"
#include "gpio.h"
#include "hc595.h"
#include <stdbool.h>

Smg_Data_Struct smg_data;

static GPIO_Struct DIS1, DIS2, DIS3, DIS4;

/* 段码表，索引 10 为“熄灭”（用于高位自动消隐），索引超出 0~10 时也按熄灭处理 */
static const uint8_t smg_code[11] = {0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90, 0xFF};

static uint8_t Smg_Code(uint8_t n)
{
	return smg_code[(n < 11) ? n : 10];
}

void Smg_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

    DIS1.GPIOx = GPIOF;  DIS1.GPIO_Pin = GPIO_PIN_1;
    DIS2.GPIOx = GPIOA;  DIS2.GPIO_Pin = GPIO_PIN_5;
    DIS3.GPIOx = GPIOD;  DIS3.GPIO_Pin = GPIO_PIN_7;
    DIS4.GPIOx = GPIOA;  DIS4.GPIO_Pin = GPIO_PIN_4;

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();

    GPIO_InitStruct.Pin = DIS1.GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; 
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(DIS1.GPIOx, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DIS2.GPIO_Pin;
    HAL_GPIO_Init(DIS2.GPIOx, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DIS3.GPIO_Pin;
    HAL_GPIO_Init(DIS3.GPIOx, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DIS4.GPIO_Pin;
    HAL_GPIO_Init(DIS4.GPIOx, &GPIO_InitStruct);

    HAL_GPIO_WritePin(DIS1.GPIOx, DIS1.GPIO_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(DIS2.GPIOx, DIS2.GPIO_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(DIS3.GPIOx, DIS3.GPIO_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(DIS4.GPIOx, DIS4.GPIO_Pin, GPIO_PIN_SET);
}

static void Segment_Set(uint8_t code, uint8_t point)
{
	if(point == 1)
	{
		code &= 0x7F;
	}

	Hc595_Out(code);
}

void Smg_Scan(void)
{
	static uint8_t pos = 1;

	if(pos == 1)
	{
		Segment_Set(0xff, 0);
		HAL_GPIO_WritePin(DIS1.GPIOx, DIS1.GPIO_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(DIS2.GPIOx, DIS2.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS3.GPIOx, DIS3.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS4.GPIOx, DIS4.GPIO_Pin, GPIO_PIN_SET);
		if(smg_data.point1 == true)
		{
			Segment_Set(Smg_Code(smg_data.num1), 1);
		}
		else
		{
			Segment_Set(Smg_Code(smg_data.num1), 0);
		}
	}
	else if(pos == 2)
	{
		Segment_Set(0xff, 0);
		HAL_GPIO_WritePin(DIS1.GPIOx, DIS1.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS2.GPIOx, DIS2.GPIO_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(DIS3.GPIOx, DIS3.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS4.GPIOx, DIS4.GPIO_Pin, GPIO_PIN_SET);
		if(smg_data.point2 == true)
		{
			Segment_Set(Smg_Code(smg_data.num2), 1);
		}
		else
		{
			Segment_Set(Smg_Code(smg_data.num2), 0);
		}
	}
	else if(pos == 3)
	{
		Segment_Set(0xff, 0);
		HAL_GPIO_WritePin(DIS1.GPIOx, DIS1.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS2.GPIOx, DIS2.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS3.GPIOx, DIS3.GPIO_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(DIS4.GPIOx, DIS4.GPIO_Pin, GPIO_PIN_SET);
		if(smg_data.point3 == true)
		{
			Segment_Set(Smg_Code(smg_data.num3), 1);
		}
		else
		{
			Segment_Set(Smg_Code(smg_data.num3), 0);
		}
	}
	else if(pos == 4)
	{
		Segment_Set(0xff, 0);
		HAL_GPIO_WritePin(DIS1.GPIOx, DIS1.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS2.GPIOx, DIS2.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS3.GPIOx, DIS3.GPIO_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(DIS4.GPIOx, DIS4.GPIO_Pin, GPIO_PIN_RESET);
		if(smg_data.point4 == true)
		{
			Segment_Set(Smg_Code(smg_data.num4), 1);
		}
		else
		{
			Segment_Set(Smg_Code(smg_data.num4), 0);
		}
	}

	pos++;
	if(pos >= 5)
	{
		pos = 1;
	}
}






#include "main.h"
#include "core.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"
#include "tim.h"

#include "uart_log.h"
#include "beep.h"
#include "led.h"
#include "touch_key.h"
#include "lcd.h"
#include "hc595.h"
#include "smg.h"
#include "ws2812.h"
#include "ultrasonic.h"
#include "stepmotor.h"

#include "app.h"

int main(void)
{
	HAL_Init();
	SystemClock_Config();
	MX_GPIO_Init();
	MX_SPI1_Init();
	MX_USART1_UART_Init();
	MX_TIM1_Init();

	Beep_Init();
	Led_Init();
	Touch_Key_Init();
	Lcd_Pin_Init();
	Lcd_Init();
	HAL_Delay(1000);
	Lcd_Clear(BLACK);

	Hc595_Init();
	Smg_Init();
	Ws2812_Init();
	Ultrasonic_Init();
	Step_Motor_Init();


	Beep_Control(BEEP_ON);
	HAL_Delay(50);
	Beep_Control(BEEP_OFF);

	App_Init();

	while (1)
	{
		App_Loop();
	}
}

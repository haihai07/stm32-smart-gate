
#include "app.h"

#include <stdbool.h>

#include "beep.h"
#include "lcd.h"
#include "smg.h"
#include "ws2812.h"
#include "ultrasonic.h"
#include "stepmotor.h"
#include "touch_key.h"
#include "hz_font.h"

#define MOTOR_CYCLE_PER_REV     512u
#define MOTOR_CYCLE(deg)        ((uint16_t)((uint32_t)MOTOR_CYCLE_PER_REV * (deg) / 360u))

#define GATE_OPEN_DIR           0u   
#define GATE_CLOSE_DIR          1u  


#define RGB_LEVEL               90u


#define DIST_IDLE_MIN           50   
#define DIST_PASS_MAX           30   
                                 


#define DIST_NO_ECHO            199u


#define SMG_BLANK               10u


#define MEASURE_PERIOD          100u


static const uint8_t PAT_O[5] = {   
	0x1F, 0x1F, 0x1F, 0x1F, 0x1F
};

static const uint8_t PAT_ARROW[5] = {  
	0x04,                             
	0x0E,                             
	0x15,                             
	0x04,                              
	0x04                            
};
static const uint8_t PAT_X[5] = {     
	0x11,                          
	0x0A,                           
	0x04,                             
	0x0A,                             
	0x11                          
};


/* WS2812 灯珠编号表：逻辑坐标 (row, col) -> 物理灯号。
 * 0..7 覆盖恒等、镜像、旋转与转置；8/9 覆盖两种蛇形走线。
 * C 键自检后进入校准预览，左右键切换，D 键确认并进入运行。
 */
static const uint8_t led_map[10][25] =
{
	{ 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24},
	{20, 21, 22, 23, 24, 15, 16, 17, 18, 19, 10, 11, 12, 13, 14,  5,  6,  7,  8,  9,  0,  1,  2,  3,  4},
	{ 4,  3,  2,  1,  0,  9,  8,  7,  6,  5, 14, 13, 12, 11, 10, 19, 18, 17, 16, 15, 24, 23, 22, 21, 20},
	{24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1,  0},
	{ 0,  5, 10, 15, 20,  1,  6, 11, 16, 21,  2,  7, 12, 17, 22,  3,  8, 13, 18, 23,  4,  9, 14, 19, 24},
	{24, 19, 14,  9,  4, 23, 18, 13,  8,  3, 22, 17, 12,  7,  2, 21, 16, 11,  6,  1, 20, 15, 10,  5,  0},
	{ 4,  9, 14, 19, 24,  3,  8, 13, 18, 23,  2,  7, 12, 17, 22,  1,  6, 11, 16, 21,  0,  5, 10, 15, 20},
	{20, 15, 10,  5,  0, 21, 16, 11,  6,  1, 22, 17, 12,  7,  2, 23, 18, 13,  8,  3, 24, 19, 14,  9,  4},
	{ 0,  1,  2,  3,  4,  9,  8,  7,  6,  5, 10, 11, 12, 13, 14, 19, 18, 17, 16, 15, 20, 21, 22, 23, 24},
	{ 4,  3,  2,  1,  0,  5,  6,  7,  8,  9, 14, 13, 12, 11, 10, 15, 16, 17, 18, 19, 24, 23, 22, 21, 20}
};

#define LED_ORIENTATION_COUNT (sizeof(led_map) / sizeof(led_map[0]))
static uint8_t g_led_orientation = 0;


static const uint8_t S_TITLE1[] = {HZ_SU, HZ_JI, HZ_JIANG, HZ_XIN, HZ_END};
static const uint8_t S_TITLE2[] = {HZ_ZHI, HZ_NENG, HZ_YING, HZ_JIAN, HZ_ZHUANG,
                                   HZ_DIAO, HZ_YUAN, HZ_SAI, HZ_XIANG, HZ_END};
static const uint8_t S_SMG_CHECK[]  = {HZ_SHU, HZ_MA, HZ_GUAN, HZ_ZI, HZ_JIAN_B, HZ_COLON, HZ_END};
static const uint8_t S_MOTOR_CHECK[]= {HZ_DIAN, HZ_JI_B, HZ_ZI, HZ_JIAN_B, HZ_COLON, HZ_END};
static const uint8_t S_LED_CHECK[]  = {HZ_CAI, HZ_DENG, HZ_JU, HZ_ZHEN, HZ_COLON, HZ_END};

static const uint8_t S_SYS_START[]  = {HZ_ZHI, HZ_NENG, HZ_XI, HZ_TONG, HZ_QI, HZ_DONG, HZ_END};
static const uint8_t S_NO_CAR[]     = {HZ_WEI, HZ_JIAN_B, HZ_CE, HZ_DAO_B, HZ_CHE, HZ_LIANG, HZ_END};
static const uint8_t S_CAR[]        = {HZ_JIAN_B, HZ_CE, HZ_DAO_B, HZ_CHE, HZ_LIANG, HZ_END};
static const uint8_t S_GATE_OPEN[]  = {HZ_KAI, HZ_QI, HZ_DAO, HZ_ZHA, HZ_END};
static const uint8_t S_CAR_PASS[]   = {HZ_CHE, HZ_LIANG, HZ_TONG_B, HZ_GUO, HZ_END};
static const uint8_t S_GATE_CLOSE[] = {HZ_GUAN_B, HZ_BI, HZ_DAO, HZ_ZHA, HZ_END};



typedef enum
{
	ST_IDLE = 0,   
	ST_NEAR,       
	ST_PASS,       
} Gate_State_Enum;

static uint8_t g_smg_ok   = 0;
static uint8_t g_motor_ok = 0;
static uint8_t g_led_ok   = 0;

static uint8_t g_system_mode = 0;        
static Gate_State_Enum g_state = ST_IDLE;
static uint8_t g_gate_open = 0;            
static uint32_t g_last_measure = 0;



static void Ws2812_RefreshSafe(void)
{
	__disable_irq();
	Ws2812_Refresh();
	__enable_irq();
}

static void Ws2812_SetColor(uint8_t r, uint8_t g, uint8_t b)
{
	uint8_t i;
	for (i = 0; i < 25; i++)
	{
		ws2812_color_buffer[i].r = r;
		ws2812_color_buffer[i].g = g;
		ws2812_color_buffer[i].b = b;
	}
}

static void Ws2812_SolidColor(uint8_t r, uint8_t g, uint8_t b)
{
	Ws2812_SetColor(r, g, b);
	Ws2812_RefreshSafe();
}


static void Ws2812_ShowPattern(const uint8_t pat[5], uint8_t r, uint8_t g, uint8_t b)
{
	uint8_t row, col;
	Ws2812_SetColor(0, 0, 0);
	for (row = 0; row < 5; row++)
	{
		for (col = 0; col < 5; col++)
		{
			if (pat[row] & ((uint8_t)1 << col))
			{
				uint8_t i = led_map[g_led_orientation][row * 5u + col];
				ws2812_color_buffer[i].r = r;
				ws2812_color_buffer[i].g = g;
				ws2812_color_buffer[i].b = b;
			}
		}
	}
	Ws2812_RefreshSafe();
}


static void Smg_ShowNumber(uint16_t value)
{
	if (value > 9999u)
	{
		value = 9999u;
	}
	smg_data.num1 = (uint8_t)(value / 1000u);
	smg_data.num2 = (uint8_t)((value / 100u) % 10u);
	smg_data.num3 = (uint8_t)((value / 10u) % 10u);
	smg_data.num4 = (uint8_t)(value % 10u);

	if (smg_data.num1 == 0)
	{
		smg_data.num1 = SMG_BLANK;
		if (smg_data.num2 == 0)
		{
			smg_data.num2 = SMG_BLANK;
			if (smg_data.num3 == 0)
			{
				smg_data.num3 = SMG_BLANK;
			}
		}
	}
	smg_data.point1 = smg_data.point2 = smg_data.point3 = smg_data.point4 = false;
}


static void Smg_Show8888(void)
{
	smg_data.num1 = smg_data.num2 = smg_data.num3 = smg_data.num4 = 8;
	smg_data.point1 = smg_data.point2 = smg_data.point3 = smg_data.point4 = false;
}


static void Lcd_DrawTitle(void)
{
	Hz16_ShowString((LCD_W_SIZE - 4 * 16) / 2, 10, S_TITLE1, WHITE);
	Hz16_ShowString((LCD_W_SIZE - Hz16_StrLen(S_TITLE2) * 16) / 2, 34, S_TITLE2, WHITE);
}


static void Lcd_ShowCheckLine(uint16_t y, const uint8_t *text, uint8_t ok)
{
	uint16_t x = 40;
	Hz16_ShowString(x, y, text, WHITE);
	x += Hz16_StrLen(text) * 16 + 8;
	Lcd_ShowString(x, y, ok ? (char *)"OK" : (char *)"XX", SHOW_SIZE_16, WHITE);
}

static void Lcd_ShowSelfCheckScreen(void)
{
	Lcd_Clear(BLACK);
	Lcd_DrawTitle();
	Lcd_ShowCheckLine(90,  S_SMG_CHECK,  g_smg_ok);
	Lcd_ShowCheckLine(120, S_MOTOR_CHECK, g_motor_ok);
	Lcd_ShowCheckLine(150, S_LED_CHECK,  g_led_ok);
}


static void Lcd_ShowGateScreen(const uint8_t *line1, const uint8_t *line2)
{
	Lcd_Clear(BLACK);
	Lcd_DrawTitle();
	Hz16_ShowString((LCD_W_SIZE - Hz16_StrLen(line1) * 16) / 2, 100, line1, WHITE);
	Hz16_ShowString((LCD_W_SIZE - Hz16_StrLen(line2) * 16) / 2, 140, line2, WHITE);
}


static uint16_t Ultrasonic_ReadCm(void)
{
	uint32_t t0;
	bool valid;
	float dist;

	Ultrasonic_Send();


	t0 = HAL_GetTick();
	while (HAL_GPIO_ReadPin(ECHO.GPIOx, ECHO.GPIO_Pin) == GPIO_PIN_RESET)
	{
		if ((HAL_GetTick() - t0) >= 40u)
		{
			return DIST_NO_ECHO;
		}
	}


	t0 = HAL_GetTick();
	while (HAL_GPIO_ReadPin(ECHO.GPIOx, ECHO.GPIO_Pin) == GPIO_PIN_SET)
	{
		if ((HAL_GetTick() - t0) >= 40u)
		{
			return DIST_NO_ECHO;
		}
	}

	HAL_Delay(1);                    

	__disable_irq();
	valid = ultrasonic_data.state;
	dist  = ultrasonic_data.distance;
	__enable_irq();

	if (!valid || dist < 0.0f || dist > 400.0f)
	{
		return DIST_NO_ECHO;
	}
	return (uint16_t)(dist + 0.5f);
}


static void SelfCheck_Smg(void)     
{
	Smg_Show8888();
	g_smg_ok = 1;
	Lcd_ShowSelfCheckScreen();
}

static void SelfCheck_Motor(void)    
{
	Lcd_ShowSelfCheckScreen();      
	Step_Motor_Run(0, MOTOR_CYCLE(180));
	Step_Motor_Init();               
	g_motor_ok = 1;
	Lcd_ShowSelfCheckScreen();      
}

/* 预览必须留在自检模式，不能开始测距和驱动道闸。 */
static uint8_t g_led_calibrating = 0;

static void LedCalibration_Show(void)
{
	char text[16];
	Ws2812_ShowPattern(PAT_ARROW, 0, RGB_LEVEL, 0);
	Lcd_Clear(BLACK);
	Lcd_DrawTitle();
	Hz16_ShowString(20, 90, (const uint8_t *)S_CAR, WHITE);
	Lcd_ShowString(20, 120, (char *)"WS2812 ORIENT", SHOW_SIZE_16, WHITE);
	Lcd_ShowString(20, 146, (char *)"LEFT/RIGHT: CHANGE", SHOW_SIZE_16, WHITE);
	Lcd_ShowString(20, 172, (char *)"D: SAVE AND RUN", SHOW_SIZE_16, WHITE);
	text[0] = (char)('0' + g_led_orientation / 10u);
	text[1] = (char)('0' + g_led_orientation % 10u);
	text[2] = '\0';
	Lcd_ShowString(260, 120, text, SHOW_SIZE_16, YELLOW);
}

static void SelfCheck_Ws2812(void)
{
	Lcd_ShowSelfCheckScreen();

	Ws2812_SolidColor(RGB_LEVEL, 0, 0);          HAL_Delay(2000);
	Ws2812_SolidColor(0, RGB_LEVEL, 0);          HAL_Delay(2000);
	Ws2812_SolidColor(0, 0, RGB_LEVEL);          HAL_Delay(2000);
	Ws2812_SolidColor(RGB_LEVEL, RGB_LEVEL, 0);  HAL_Delay(2000);

	/* 进入方向校准预览，方向配置只保留到本次上电。 */
	g_led_ok = 1;
	LedCalibration_Show();
}


static void Gate_EnterState(Gate_State_Enum st)
{
	g_state = st;

	switch (st)
	{
		case ST_IDLE:   
			Ws2812_ShowPattern(PAT_O, RGB_LEVEL, RGB_LEVEL, 0);
			Lcd_ShowGateScreen(S_SYS_START, S_NO_CAR);
			break;

		case ST_NEAR:   
			Ws2812_ShowPattern(PAT_ARROW, 0, RGB_LEVEL, 0);
			Lcd_ShowGateScreen(S_CAR, S_GATE_OPEN);
			if (!g_gate_open)
			{
				Step_Motor_Run(GATE_OPEN_DIR, MOTOR_CYCLE(90));
				Step_Motor_Init();      
				g_gate_open = 1;
			}
			break;

		case ST_PASS:   
			Ws2812_ShowPattern(PAT_X, RGB_LEVEL, 0, 0);
			Lcd_ShowGateScreen(S_CAR_PASS, S_GATE_CLOSE);
			if (g_gate_open)
			{
				Step_Motor_Run(GATE_CLOSE_DIR, MOTOR_CYCLE(90));
				Step_Motor_Init();
				g_gate_open = 0;
			}
			break;

		default:
			break;
	}
}


static void Gate_UpdateByDistance(uint16_t dist)
{
	Gate_State_Enum st;

	if (dist < DIST_PASS_MAX)        
	{
		st = ST_PASS;
	}
	else if (dist <= DIST_IDLE_MIN) 
	{
		st = ST_NEAR;
	}
	else                         
	{
		st = ST_IDLE;
	}

	if (st != g_state)
	{
		Gate_EnterState(st);
	}
}


static void App_HandleKey(TOUCH_KEY_Enum key)
{

	/* 校准预览：左右键只换方向，D 确认；A/B/C 返回自检界面。 */
	if (g_led_calibrating)
	{
		switch (key)
		{
			case TOUCH_KEY_LEFT:
				g_led_orientation = (uint8_t)((g_led_orientation + LED_ORIENTATION_COUNT - 1u)
				                             % LED_ORIENTATION_COUNT);
				LedCalibration_Show();
				break;
			case TOUCH_KEY_RIGHT:
				g_led_orientation = (uint8_t)((g_led_orientation + 1u) % LED_ORIENTATION_COUNT);
				LedCalibration_Show();
				break;
			case TOUCH_KEY_D:
				g_led_calibrating = 0;
				g_system_mode = 1;
				g_state = ST_IDLE;
				g_gate_open = 0;
				Gate_EnterState(ST_IDLE);
				break;
			case TOUCH_KEY_A:
				g_led_calibrating = 0;
				SelfCheck_Smg();
				break;
			case TOUCH_KEY_B:
				g_led_calibrating = 0;
				SelfCheck_Motor();
				break;
			case TOUCH_KEY_C:
				g_led_calibrating = 0;
				SelfCheck_Ws2812();
				break;
			default:
				break;
		}
		return;
	}

	if (key == TOUCH_KEY_A || key == TOUCH_KEY_B || key == TOUCH_KEY_C)
	{
		g_system_mode = 0;
	}

	switch (key)
	{
		case TOUCH_KEY_A:
			SelfCheck_Smg();
			break;

		case TOUCH_KEY_B:
			SelfCheck_Motor();
			break;

		case TOUCH_KEY_C:
			g_led_calibrating = 1;
			SelfCheck_Ws2812();
			break;

		case TOUCH_KEY_D:
			g_system_mode = 1;
			g_state = ST_IDLE;
			g_gate_open = 0;
			Gate_EnterState(ST_IDLE);
			break;

		default:
			break;
	}
}


void App_Init(void)
{
	g_led_calibrating = 0;
	g_led_orientation = 0;
	Ws2812_SolidColor(0, 0, 0);       
	Smg_Show8888();                  

	g_smg_ok = g_motor_ok = g_led_ok = 0;
	Lcd_ShowSelfCheckScreen();        
}

void App_Loop(void)
{
	TOUCH_KEY_Enum key;

	if (Touch_Key_Value != TOUCH_KEY_NONE)
	{
		key = Touch_Key_Value;
		Touch_Key_Value = TOUCH_KEY_NONE;

		Beep_Control(BEEP_ON);
		HAL_Delay(20);
		Beep_Control(BEEP_OFF);

		App_HandleKey(key);
	}

	if (g_system_mode)
	{
		
		if ((HAL_GetTick() - g_last_measure) >= MEASURE_PERIOD)
		{
			uint16_t dist = Ultrasonic_ReadCm();
			g_last_measure = HAL_GetTick();

			Smg_ShowNumber(dist);     
			Gate_UpdateByDistance(dist);
		}
	}
}

#ifndef __WS2812_H
#define __WS2812_H
#include <stdint.h>

typedef struct
{
	uint8_t r;
	uint8_t g;
	uint8_t b;
}Ws2812_Color_Struct;

extern Ws2812_Color_Struct ws2812_color_buffer[25];

void Ws2812_Init(void);
void Ws2812_Refresh(void);
#endif

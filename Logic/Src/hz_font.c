#include "hz_font.h"
#include "lcd.h"

/* 显示一个由字库 id 组成的字符串，以 HZ_END 结束；每个汉字 16x16 */
void Hz16_ShowString(uint16_t x, uint16_t y, const uint8_t *ids, uint16_t color)
{
	uint8_t buf[32]; /* 一行 16 个像素的 RGB565 数据 */

	while (*ids != HZ_END)
	{
		const uint8_t *msk = hz16_masks[*ids];
		uint8_t r, c;

		Lcd_Window_Set(x, y, x + 15, y + 15);
		for (r = 0; r < 16; r++)
		{
			uint16_t row = (uint16_t)msk[2 * r] | ((uint16_t)msk[2 * r + 1] << 8);
			for (c = 0; c < 16; c++)
			{
				uint16_t px = (row & ((uint16_t)1 << c)) ? color : LCD_BACKGROUND;
				buf[2 * c] = (uint8_t)(px >> 8);
				buf[2 * c + 1] = (uint8_t)(px & 0xFF);
			}
			Lcd_Write_Data(buf, 32);
		}
		x += 16;
		ids++;
	}
}

/* 返回字符串中的汉字个数（不含结束符） */
uint16_t Hz16_StrLen(const uint8_t *ids)
{
	uint16_t n = 0;
	while (*ids != HZ_END)
	{
		n++;
		ids++;
	}
	return n;
}

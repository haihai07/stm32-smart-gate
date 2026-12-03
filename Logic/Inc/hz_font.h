#ifndef __HZ_FONT_H__
#define __HZ_FONT_H__

#include <stdint.h>

/* 汉字显示结束标记 */
#define HZ_END	0xFF

/* 字库索引（每个id对应一个16x16汉字） */
typedef enum
{
	HZ_SU = 0,   /* 苏 */
	HZ_JI = 1,   /* 技 */
	HZ_JIANG = 2,   /* 匠 */
	HZ_XIN = 3,   /* 心 */
	HZ_ZHI = 4,   /* 智 */
	HZ_NENG = 5,   /* 能 */
	HZ_YING = 6,   /* 硬 */
	HZ_JIAN = 7,   /* 件 */
	HZ_ZHUANG = 8,   /* 装 */
	HZ_DIAO = 9,   /* 调 */
	HZ_YUAN = 10,   /* 员 */
	HZ_SAI = 11,   /* 赛 */
	HZ_XIANG = 12,   /* 项 */
	HZ_SHU = 13,   /* 数 */
	HZ_MA = 14,   /* 码 */
	HZ_GUAN = 15,   /* 管 */
	HZ_ZI = 16,   /* 自 */
	HZ_JIAN_B = 17,   /* 检 */
	HZ_DIAN = 18,   /* 电 */
	HZ_JI_B = 19,   /* 机 */
	HZ_CAI = 20,   /* 彩 */
	HZ_DENG = 21,   /* 灯 */
	HZ_JU = 22,   /* 矩 */
	HZ_ZHEN = 23,   /* 阵 */
	HZ_XI = 24,   /* 系 */
	HZ_TONG = 25,   /* 统 */
	HZ_QI = 26,   /* 启 */
	HZ_DONG = 27,   /* 动 */
	HZ_WEI = 28,   /* 未 */
	HZ_CE = 29,   /* 测 */
	HZ_DAO_B = 30,   /* 到 */
	HZ_CHE = 31,   /* 车 */
	HZ_LIANG = 32,   /* 辆 */
	HZ_KAI = 33,   /* 开 */
	HZ_DAO = 34,   /* 道 */
	HZ_ZHA = 35,   /* 闸 */
	HZ_TONG_B = 36,   /* 通 */
	HZ_GUO = 37,   /* 过 */
	HZ_GUAN_B = 38,   /* 关 */
	HZ_BI = 39,   /* 闭 */
	HZ_COLON = 40,   /* ： */
	HZ16_NUM
} Hz16_Id_Enum;

extern const uint8_t hz16_masks[HZ16_NUM][32];

void Hz16_ShowString(uint16_t x, uint16_t y, const uint8_t *ids, uint16_t color);
uint16_t Hz16_StrLen(const uint8_t *ids);

#endif

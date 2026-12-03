#ifndef __CORE_H__
#define __CORE_H__

#include "stdint.h"

void SystemClock_Config(void); //系统时钟初始化
void Error_Handler(void); //硬件错误中断回调函数
void Soft_Delay_Us(uint16_t time); //软件微秒延时

#endif


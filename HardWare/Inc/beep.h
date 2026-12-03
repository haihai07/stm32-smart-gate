#ifndef __BEEP_H__
#define __BEEP_H__

#include "gpio.h"

typedef enum
{
    BEEP_OFF = 0,
    BEEP_ON,
} BEEP_State;  //蜂鸣器状态枚举

extern GPIO_Struct BEEP_Pin;

void Beep_Init(void);
void Beep_Control(BEEP_State state);

#endif




#ifndef __APP_H__
#define __APP_H__

#include <stdint.h>

/* 应用层初始化：上电后调用一次，完成自检/系统界面与初始状态 */
void App_Init(void);

/* 主循环：触摸按键处理 + 超声波测距 + 道闸状态机 */
void App_Loop(void);

#endif

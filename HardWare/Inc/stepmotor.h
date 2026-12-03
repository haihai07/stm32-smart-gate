#ifndef __STEPMOTOR_H__
#define __STEPMOTOR_H__

#include <stdint.h>

void Step_Motor_Init(void);
void Step_Motor_Run(uint8_t dir, uint16_t step);

#endif




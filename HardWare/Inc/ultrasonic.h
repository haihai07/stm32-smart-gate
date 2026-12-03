#ifndef __ULTRASONIC_H__
#define __ULTRASONIC_H__

#include "stdbool.h"
#include "gpio.h"

typedef struct Ultrasonic_Str
{
	bool state;
	float distance;
}Ultrasonic_Struct;

extern Ultrasonic_Struct ultrasonic_data;
extern GPIO_Struct ECHO;

void Ultrasonic_Init(void);
void Ultrasonic_Send(void);

#endif



#ifndef __SMG_H__
#define __SMG_H__

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
	uint8_t num1;
	uint8_t num2;
	uint8_t num3;
	uint8_t num4;
	bool point1;
	bool point2;
	bool point3;
	bool point4;
}Smg_Data_Struct;

extern Smg_Data_Struct smg_data;

void Smg_Init(void);
void Smg_Scan(void);

#endif



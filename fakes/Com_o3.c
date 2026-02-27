/*
 * Com_o3.c
 *
 *  Created on: Jan 28, 2026
 *      Author: Roberto.Sanchez
 */


#include <stdio.h>
#include <string.h>
#include "Com_o3.h"
#include "../test/sim_com_o3.h"

COM_O3_LOOP_BUFFER_T comBuff;

void COM_O3_Init(void)
{
//	printf("COM_O3_Init (fake)\n");
	comBuff.head = 0;
	comBuff.tail = 0;
	memset(comBuff.data, 0, COM_O3_LOOP_BUFFER_LEN);
}

void COM_O3_Clear(void)
{
	printf("COM_O3_Clear (fake)\n");
	comBuff.head = 0;
	comBuff.tail = 0;
}

void COM_O3_SendConst(const char *Data)
{
	printf("COM_O3_SendConst (fake): %s\n", Data);
	sim_COM_O3_SendConst(Data);
    return;
}

void COM_O3_Send(uint8_t *Data)
{
	printf("COM_O3_Send (fake): %s\n", Data);
	sim_COM_O3_Send(Data);
    return;
}

void COM_O3_PutString(uint8_t *Data)
{
//	printf("COM_O3_PutString (fake): %s\n", Data);
	sim_COM_O3_PutString(Data);
    return;
}

void COM_O3_PollRx(void)
{
	printf("COM_O3_PollRx (fake)\n");
	sim_COM_O3_PollRx();
    return;
}

uint8_t COM_O3_GetChar(uint8_t *data)
{
	uint8_t ret = sim_COM_O3_GetChar(data);
//	printf("COM_O3_GetChar (fake): %s [0x%02X]\n", data, *data);
	return ret;
}

uint8_t COM_O3_DataAvailable(void)
{
	uint8_t available = sim_COM_O3_DataAvailable();
//	printf("COM_O3_DataAvailable (fake): %d\n", available);
	return available;
}


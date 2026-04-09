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


#define COM_O3_LOOP_BUFFER_LEN	128

typedef struct com_o3_loopBuffer_t
{
	uint8_t head;
	uint8_t tail;
	uint8_t data[COM_O3_LOOP_BUFFER_LEN];
}COM_O3_LOOP_BUFFER_T;

COM_O3_LOOP_BUFFER_T comBuff;

void dep_o3_com_init(void)
{
//	printf("COM_O3_Init (fake)\n");
	comBuff.head = 0;
	comBuff.tail = 0;
	memset(comBuff.data, 0, COM_O3_LOOP_BUFFER_LEN);
}

void dep_o3_com_clear(void)
{
	printf("COM_O3_Clear (fake)\n");
	comBuff.head = 0;
	comBuff.tail = 0;
}

void dep_o3_com_sendConst(const char *Data)
{
	printf("COM_O3_SendConst (fake): %s\n", Data);
	sim_COM_O3_SendConst(Data);
    return;
}

void dep_o3_com_send(uint8_t *Data)
{
	printf("COM_O3_Send (fake): %s\n", Data);
	sim_COM_O3_Send(Data);
    return;
}

void dep_o3_com_putString(uint8_t *Data)
{
//	printf("COM_O3_PutString (fake): %s\n", Data);
	sim_COM_O3_PutString(Data);
    return;
}

void dep_o3_com_pollRx(void)
{
	printf("COM_O3_PollRx (fake)\n");
	sim_COM_O3_PollRx();
    return;
}

uint8_t dep_o3_com_getChar(uint8_t *data)
{
	uint8_t ret = sim_COM_O3_GetChar(data);
//	printf("COM_O3_GetChar (fake): %s [0x%02X]\n", data, *data);
	return ret;
}

uint8_t dep_o3_com_dataAvailable(void)
{
	uint8_t available = sim_COM_O3_DataAvailable();
//	printf("COM_O3_DataAvailable (fake): %d\n", available);
	return available;
}

/* ---- Platform ---- */

void dep_o3_softwareReset(void)
{
}

void dep_o3_beep(void)
{
}
/* ---- Debug output ---- */

void dep_o3_printf(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vprintf(fmt, args);
	va_end(args);
}

void dep_o3_vprintf(const char *fmt, va_list args)
{
	vprintf(fmt, args);
}
// Reinicia todas las variables internas del simulador
#ifndef SIM_COM_O3_H
#define SIM_COM_O3_H
#include <stdint.h>
void sim_COM_O3_InitLog(const char *log_path);
void sim_COM_O3_PutString(uint8_t *Data);
void sim_COM_O3_Send(uint8_t *Data);
void sim_COM_O3_SendConst(const char *Data);
void sim_COM_O3_PollRx(void);
uint8_t sim_COM_O3_GetChar(uint8_t *data);
uint8_t sim_COM_O3_DataAvailable(void);

typedef enum {
	TEST_O3_NOT_STARTED = 0,
	TEST_O3_RUNNING = 1,
	TEST_O3_FINISHED = 2,
	TEST_O3_ERROR = 3
} TEST_O3_STATE;

TEST_O3_STATE sim_com_o3_get_state(void);
void sim_com_o3_set_state(TEST_O3_STATE state);
void sim_com_o3_reset(void);
int sim_com_o3_get_last_log_line(void);

#endif

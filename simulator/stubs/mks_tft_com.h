#ifndef SIM_MKS_TFT_COM_H
#define SIM_MKS_TFT_COM_H
#include "mks_tft_fifo.h"
typedef enum { pr_wait_idle = 0, pr_wait_cmd, pr_wait_data } PR_WAIT_STATUS;
typedef struct { PR_WAIT_STATUS prWaitStatus; } USART2DATATYPE;
extern USART2DATATYPE usart2Data;
extern TFT_FIFO gcodeCmdTxFIFO;
#endif

#ifndef BOARD_H_
#define BOARD_H_

#include <stddef.h>
#include <stdint.h>
#include "MicroHID.h"

typedef struct Board Board_st;

struct Board{
	MicroHID_st usbHid;
};

#ifdef __cplusplus
extern "C" {
#endif

void Board_Init(Board_st* _board);

#ifdef __cplusplus
}
#endif

#endif

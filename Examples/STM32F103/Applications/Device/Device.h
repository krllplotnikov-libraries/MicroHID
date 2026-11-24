#ifndef DEVICE_H_
#define DEVICE_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "MicroHID.h"

#define DEVICE_USB_INTERFACE_KEYBOARD   0
#define DEVICE_USB_INTERFACE_MOUSE      1
#define DEVICE_USB_INTERFACE_COUNT      2
#define DEVICE_MOUSE_SIDE_STEP_COUNT    50
#define DEVICE_MOUSE_STEP_SIZE          2

enum Device_State{
	DEVICE_STATE_ERROR,
	DEVICE_STATE_WAIT_CONFIGURED,
	DEVICE_STATE_TYPING,
	DEVICE_STATE_MOVING_MOUSE,
	DEVICE_STATE_DONE
};

typedef enum Device_State Device_State_et;

typedef struct Device_Descriptor Device_Descriptor_st;
typedef struct Device            Device_st;

struct Device_Descriptor{
	MicroHID_st* usbHid;
};

struct Device{
	Device_Descriptor_st descriptor;

	Device_State_et      state;
	uint8_t              textIndex;
	bool                 keyPressed;
	uint16_t             mouseStep;
	uint8_t              keyboardLeds;
	uint32_t             usbErrorCount;
};

#ifdef __cplusplus
extern "C" {
#endif

void Device_Init(Device_st* _device, Device_Descriptor_st* _descriptor);
void Device_Run(Device_st* _device);

#ifdef __cplusplus
}
#endif

#endif

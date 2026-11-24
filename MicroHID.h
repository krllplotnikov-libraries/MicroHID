#ifndef MICROHID_H_
#define MICROHID_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "MicroHIDReport.h"

#ifndef MICROHID_INTERFACE_COUNT_MAX
#define MICROHID_INTERFACE_COUNT_MAX            2
#endif

#ifndef MICROHID_ENDPOINT0_SIZE
#define MICROHID_ENDPOINT0_SIZE                 64
#endif

#ifndef MICROHID_ENDPOINT_SIZE_MAX
#define MICROHID_ENDPOINT_SIZE_MAX              64
#endif

#ifndef MICROHID_CONTROL_BUFFER_SIZE
#define MICROHID_CONTROL_BUFFER_SIZE            128
#endif

#ifndef MICROHID_EVENT_QUEUE_SIZE
#define MICROHID_EVENT_QUEUE_SIZE               16
#endif

#define MICROHID_REMOTE_WAKEUP_TIME_MS          10
#define MICROHID_SETUP_PACKET_SIZE              8
#define MICROHID_INTERFACE_NONE                 0xFF
#define MICROHID_KEYBOARD_KEY_COUNT             6
#define MICROHID_CONFIGURATION_DESCRIPTOR_SIZE  (9 + (MICROHID_INTERFACE_COUNT_MAX * 32))

enum MicroHID_Result{
	MICROHID_RESULT_OK = 0,
	MICROHID_RESULT_BUSY,
	MICROHID_RESULT_ERROR_INVALID_ARGUMENT,
	MICROHID_RESULT_ERROR_NOT_READY,
	MICROHID_RESULT_ERROR_HARDWARE,
	MICROHID_RESULT_ERROR_OVERFLOW
};

enum MicroHID_Event{
	MICROHID_EVENT_RESET,
	MICROHID_EVENT_CONFIGURED,
	MICROHID_EVENT_UNCONFIGURED,
	MICROHID_EVENT_SUSPEND,
	MICROHID_EVENT_RESUME,
	MICROHID_EVENT_REPORT_SENT,
	MICROHID_EVENT_PROTOCOL_CHANGED
};

enum MicroHID_State{
	MICROHID_STATE_STOPPED,
	MICROHID_STATE_POWERED,
	MICROHID_STATE_DEFAULT,
	MICROHID_STATE_ADDRESSED,
	MICROHID_STATE_CONFIGURED
};

enum MicroHID_ReportType{
	MICROHID_REPORT_TYPE_INVALID = 0,
	MICROHID_REPORT_TYPE_INPUT   = 1,
	MICROHID_REPORT_TYPE_OUTPUT  = 2,
	MICROHID_REPORT_TYPE_FEATURE = 3
};

enum MicroHID_Protocol{
	MICROHID_PROTOCOL_NONE     = 0,
	MICROHID_PROTOCOL_KEYBOARD = 1,
	MICROHID_PROTOCOL_MOUSE    = 2
};

enum MicroHID_ProtocolMode{
	MICROHID_PROTOCOL_MODE_BOOT   = 0,
	MICROHID_PROTOCOL_MODE_REPORT = 1
};

enum MicroHID_EndpointType{
	MICROHID_ENDPOINT_TYPE_CONTROL   = 0,
	MICROHID_ENDPOINT_TYPE_INTERRUPT = 3
};

enum MicroHID_HardwareEvent{
	MICROHID_HARDWARE_EVENT_RESET,
	MICROHID_HARDWARE_EVENT_SETUP,
	MICROHID_HARDWARE_EVENT_DATA_IN,
	MICROHID_HARDWARE_EVENT_DATA_OUT,
	MICROHID_HARDWARE_EVENT_SUSPEND,
	MICROHID_HARDWARE_EVENT_RESUME
};

enum MicroHID_ControlStage{
	MICROHID_CONTROL_STAGE_IDLE,
	MICROHID_CONTROL_STAGE_DATA_IN,
	MICROHID_CONTROL_STAGE_DATA_OUT,
	MICROHID_CONTROL_STAGE_STATUS_IN,
	MICROHID_CONTROL_STAGE_STATUS_OUT
};

typedef enum MicroHID_Result        MicroHID_Result_et;
typedef enum MicroHID_Event         MicroHID_Event_et;
typedef enum MicroHID_State         MicroHID_State_et;
typedef enum MicroHID_ReportType    MicroHID_ReportType_et;
typedef enum MicroHID_Protocol      MicroHID_Protocol_et;
typedef enum MicroHID_ProtocolMode  MicroHID_ProtocolMode_et;
typedef enum MicroHID_EndpointType  MicroHID_EndpointType_et;
typedef enum MicroHID_HardwareEvent MicroHID_HardwareEvent_et;
typedef enum MicroHID_ControlStage  MicroHID_ControlStage_et;

typedef struct MicroHID_InterfaceConfig     MicroHID_InterfaceConfig_st;
typedef struct MicroHID_Config              MicroHID_Config_st;
typedef struct MicroHID_Descriptor          MicroHID_Descriptor_st;
typedef struct MicroHID_SetupPacket         MicroHID_SetupPacket_st;
typedef struct MicroHID_Control             MicroHID_Control_st;
typedef struct MicroHID_InterfaceState      MicroHID_InterfaceState_st;
typedef struct MicroHID_HardwareEventEntry  MicroHID_HardwareEventEntry_st;
typedef struct MicroHID                     MicroHID_st;

//-----Hardware-----
typedef uint32_t           (*MicroHID_GetTick)(void);
typedef MicroHID_Result_et (*MicroHID_SetConnection)(MicroHID_st* _microHid, bool _connected);
typedef void               (*MicroHID_SetAddress)(MicroHID_st* _microHid, uint8_t _address);
typedef MicroHID_Result_et (*MicroHID_OpenEndpoint)(MicroHID_st* _microHid, uint8_t _endpointAddress, MicroHID_EndpointType_et _type, uint16_t _maxPacketSize);
typedef void               (*MicroHID_CloseEndpoint)(MicroHID_st* _microHid, uint8_t _endpointAddress);
typedef MicroHID_Result_et (*MicroHID_Transmit)(MicroHID_st* _microHid, uint8_t _endpointAddress, const uint8_t* _data, uint16_t _size);
typedef MicroHID_Result_et (*MicroHID_Receive)(MicroHID_st* _microHid, uint8_t _endpointAddress, uint8_t* _buffer, uint16_t _size);
typedef uint16_t           (*MicroHID_GetReceivedSize)(MicroHID_st* _microHid, uint8_t _endpointAddress);
typedef void               (*MicroHID_SetStall)(MicroHID_st* _microHid, uint8_t _endpointAddress, bool _stall);
typedef void               (*MicroHID_SetRemoteWakeup)(MicroHID_st* _microHid, bool _active);
//-----Hardware-----

//-----Callbacks-----
typedef void               (*MicroHID_EventCallback)(MicroHID_st* _microHid, MicroHID_Event_et _event, uint8_t _interface);
typedef uint16_t           (*MicroHID_GetReportCallback)(MicroHID_st* _microHid, uint8_t _interface, MicroHID_ReportType_et _reportType, uint8_t _reportId, uint8_t* _buffer, uint16_t _bufferSize);
typedef void               (*MicroHID_SetReportCallback)(MicroHID_st* _microHid, uint8_t _interface, MicroHID_ReportType_et _reportType, uint8_t _reportId, const uint8_t* _data, uint16_t _size);
typedef void               (*MicroHID_ErrorCallback)(MicroHID_st* _microHid, MicroHID_Result_et _result);
//-----Callbacks-----

struct MicroHID_InterfaceConfig{
	const uint8_t*       reportDescriptor;
	uint16_t             reportDescriptorSize;
	MicroHID_Protocol_et protocol;
	uint8_t              inEndpointSize;
	uint8_t              outEndpointSize;
	uint8_t              pollingIntervalMs;
};

struct MicroHID_Config{
	uint16_t                           vendorId;
	uint16_t                           productId;
	uint16_t                           deviceVersionBcd;
	const char*                        manufacturer;
	const char*                        product;
	const char*                        serialNumber;
	uint16_t                           maxPowerMa;
	bool                               selfPowered;
	bool                               remoteWakeup;
	const MicroHID_InterfaceConfig_st* interfaces;
	uint8_t                            interfaceCount;
};

struct MicroHID_Descriptor{
	MicroHID_GetTick           getTick;
	MicroHID_SetConnection     setConnection;
	MicroHID_SetAddress        setAddress;
	MicroHID_OpenEndpoint      openEndpoint;
	MicroHID_CloseEndpoint     closeEndpoint;
	MicroHID_Transmit          transmit;
	MicroHID_Receive           receive;
	MicroHID_GetReceivedSize   getReceivedSize;
	MicroHID_SetStall          setStall;
	MicroHID_SetRemoteWakeup   setRemoteWakeup;
	MicroHID_EventCallback     eventCallback;
	MicroHID_GetReportCallback getReportCallback;
	MicroHID_SetReportCallback setReportCallback;
	MicroHID_ErrorCallback     errorCallback;
	void*                      context;
};

struct MicroHID_SetupPacket{
	uint8_t  requestType;
	uint8_t  request;
	uint16_t value;
	uint16_t index;
	uint16_t length;
};

struct MicroHID_Control{
	MicroHID_SetupPacket_st  setup;
	const uint8_t*           data;
	uint16_t                 remaining;
	uint16_t                 transferred;
	bool                     zeroLengthPacket;
	MicroHID_ControlStage_et stage;
};

struct MicroHID_InterfaceState{
	MicroHID_ProtocolMode_et protocolMode;
	uint8_t                  idleRate;
	bool                     inBusy;
	bool                     inHalted;
	bool                     outHalted;
	uint16_t                 hidDescriptorOffset;
	uint8_t                  inBuffer[MICROHID_ENDPOINT_SIZE_MAX];
	uint8_t                  outBuffer[MICROHID_ENDPOINT_SIZE_MAX];
};

struct MicroHID_HardwareEventEntry{
	MicroHID_HardwareEvent_et type;
	uint8_t                   endpointNumber;
	uint8_t                   setup[MICROHID_SETUP_PACKET_SIZE];
};

struct MicroHID{
	MicroHID_Descriptor_st                  descriptor;

	const MicroHID_Config_st*               config;
	MicroHID_State_et                       state;
	bool                                    suspended;
	bool                                    remoteWakeupEnabled;
	bool                                    remoteWakeupActive;
	uint32_t                                remoteWakeupStartTime;
	MicroHID_Control_st                     control;
	MicroHID_InterfaceState_st              interfaces[MICROHID_INTERFACE_COUNT_MAX];
	uint8_t                                 configurationDescriptor[MICROHID_CONFIGURATION_DESCRIPTOR_SIZE];
	uint16_t                                configurationDescriptorSize;
	uint8_t                                 controlBuffer[MICROHID_CONTROL_BUFFER_SIZE];

	volatile MicroHID_HardwareEventEntry_st eventQueue[MICROHID_EVENT_QUEUE_SIZE];
	volatile uint8_t                        eventQueueHead;
	volatile uint8_t                        eventQueueTail;
	volatile uint8_t                        eventDropCount;
	uint8_t                                 eventDropCountHandled;
};

#ifdef __cplusplus
extern "C" {
#endif

void                     MicroHID_Init(MicroHID_st* _microHid, MicroHID_Descriptor_st* _descriptor);
void                     MicroHID_Run(MicroHID_st* _microHid);

MicroHID_Result_et       MicroHID_Start(MicroHID_st* _microHid, const MicroHID_Config_st* _config);
void                     MicroHID_Stop(MicroHID_st* _microHid);

void                     MicroHID_SetEventCallback(MicroHID_st* _microHid, MicroHID_EventCallback _callback, void* _context);
void                     MicroHID_SetGetReportCallback(MicroHID_st* _microHid, MicroHID_GetReportCallback _callback, void* _context);
void                     MicroHID_SetSetReportCallback(MicroHID_st* _microHid, MicroHID_SetReportCallback _callback, void* _context);
void                     MicroHID_SetErrorCallback(MicroHID_st* _microHid, MicroHID_ErrorCallback _callback, void* _context);

bool                     MicroHID_IsConfigured(MicroHID_st* _microHid);
bool                     MicroHID_IsSuspended(MicroHID_st* _microHid);
bool                     MicroHID_IsReady(MicroHID_st* _microHid, uint8_t _interface);
MicroHID_ProtocolMode_et MicroHID_GetProtocolMode(MicroHID_st* _microHid, uint8_t _interface);
uint8_t                  MicroHID_GetIdleRate(MicroHID_st* _microHid, uint8_t _interface);

MicroHID_Result_et       MicroHID_SendReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, const uint8_t* _data, uint16_t _size);
MicroHID_Result_et       MicroHID_SendKeyboardReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, uint8_t _modifier, const uint8_t* _keycodes);
MicroHID_Result_et       MicroHID_SendMouseReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, uint8_t _buttons, int8_t _x, int8_t _y, int8_t _wheel, int8_t _pan);
MicroHID_Result_et       MicroHID_SendConsumerReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, uint16_t _usage);
MicroHID_Result_et       MicroHID_RemoteWakeup(MicroHID_st* _microHid);

void                     MicroHID_ResetFromISR(MicroHID_st* _microHid);
void                     MicroHID_SetupFromISR(MicroHID_st* _microHid, const uint8_t* _setup);
void                     MicroHID_DataInFromISR(MicroHID_st* _microHid, uint8_t _endpointNumber);
void                     MicroHID_DataOutFromISR(MicroHID_st* _microHid, uint8_t _endpointNumber);
void                     MicroHID_SuspendFromISR(MicroHID_st* _microHid);
void                     MicroHID_ResumeFromISR(MicroHID_st* _microHid);

#ifdef __cplusplus
}
#endif

#endif

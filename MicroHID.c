#include "MicroHID.h"

//-----Configuration checks-----
#if (MICROHID_ENDPOINT0_SIZE != 8) && (MICROHID_ENDPOINT0_SIZE != 16) && (MICROHID_ENDPOINT0_SIZE != 32) && (MICROHID_ENDPOINT0_SIZE != 64)
#error "MICROHID_ENDPOINT0_SIZE must be 8, 16, 32 or 64"
#endif

#if (MICROHID_ENDPOINT_SIZE_MAX < 1) || (MICROHID_ENDPOINT_SIZE_MAX > 64)
#error "MICROHID_ENDPOINT_SIZE_MAX must be in range 1..64"
#endif

#if (MICROHID_CONTROL_BUFFER_SIZE < 18)
#error "MICROHID_CONTROL_BUFFER_SIZE must be at least 18 bytes"
#endif

#if (MICROHID_EVENT_QUEUE_SIZE < 2) || (MICROHID_EVENT_QUEUE_SIZE > 255)
#error "MICROHID_EVENT_QUEUE_SIZE must be in range 2..255"
#endif

#if (MICROHID_INTERFACE_COUNT_MAX < 1) || (MICROHID_INTERFACE_COUNT_MAX > 7)
#error "MICROHID_INTERFACE_COUNT_MAX must be in range 1..7"
#endif
//-----Configuration checks-----



//-----USB-----
#define MICROHID_SETUP_DIRECTION_IN               0x80
#define MICROHID_SETUP_TYPE_MASK                  0x60
#define MICROHID_SETUP_TYPE_STANDARD              0x00
#define MICROHID_SETUP_TYPE_CLASS                 0x20
#define MICROHID_SETUP_RECIPIENT_MASK             0x1F
#define MICROHID_SETUP_RECIPIENT_DEVICE           0x00
#define MICROHID_SETUP_RECIPIENT_INTERFACE        0x01
#define MICROHID_SETUP_RECIPIENT_ENDPOINT         0x02

#define MICROHID_REQUEST_GET_STATUS               0x00
#define MICROHID_REQUEST_CLEAR_FEATURE            0x01
#define MICROHID_REQUEST_SET_FEATURE              0x03
#define MICROHID_REQUEST_SET_ADDRESS              0x05
#define MICROHID_REQUEST_GET_DESCRIPTOR           0x06
#define MICROHID_REQUEST_GET_CONFIGURATION        0x08
#define MICROHID_REQUEST_SET_CONFIGURATION        0x09
#define MICROHID_REQUEST_GET_INTERFACE            0x0A
#define MICROHID_REQUEST_SET_INTERFACE            0x0B

#define MICROHID_REQUEST_HID_GET_REPORT           0x01
#define MICROHID_REQUEST_HID_GET_IDLE             0x02
#define MICROHID_REQUEST_HID_GET_PROTOCOL         0x03
#define MICROHID_REQUEST_HID_SET_REPORT           0x09
#define MICROHID_REQUEST_HID_SET_IDLE             0x0A
#define MICROHID_REQUEST_HID_SET_PROTOCOL         0x0B

#define MICROHID_FEATURE_ENDPOINT_HALT            0x00
#define MICROHID_FEATURE_DEVICE_REMOTE_WAKEUP     0x01

#define MICROHID_DESCRIPTOR_TYPE_DEVICE           0x01
#define MICROHID_DESCRIPTOR_TYPE_CONFIGURATION    0x02
#define MICROHID_DESCRIPTOR_TYPE_STRING           0x03
#define MICROHID_DESCRIPTOR_TYPE_INTERFACE        0x04
#define MICROHID_DESCRIPTOR_TYPE_ENDPOINT         0x05
#define MICROHID_DESCRIPTOR_TYPE_HID              0x21
#define MICROHID_DESCRIPTOR_TYPE_REPORT           0x22

#define MICROHID_DEVICE_DESCRIPTOR_SIZE           18
#define MICROHID_CONFIGURATION_HEADER_SIZE        9
#define MICROHID_INTERFACE_DESCRIPTOR_SIZE        9
#define MICROHID_HID_DESCRIPTOR_SIZE              9
#define MICROHID_ENDPOINT_DESCRIPTOR_SIZE         7

#define MICROHID_USB_VERSION_BCD                  0x0200
#define MICROHID_HID_VERSION_BCD                  0x0111
#define MICROHID_LANGUAGE_ID_ENGLISH_US           0x0409
#define MICROHID_CLASS_HID                        0x03
#define MICROHID_SUBCLASS_NONE                    0x00
#define MICROHID_SUBCLASS_BOOT                    0x01
#define MICROHID_CONFIGURATION_VALUE              1
#define MICROHID_CONFIGURATION_ATTRIBUTES         0x80
#define MICROHID_CONFIGURATION_SELF_POWERED       0x40
#define MICROHID_CONFIGURATION_REMOTE_WAKEUP      0x20
#define MICROHID_STATUS_SELF_POWERED              0x01
#define MICROHID_STATUS_REMOTE_WAKEUP             0x02
#define MICROHID_STATUS_ENDPOINT_HALT             0x01
#define MICROHID_MAX_POWER_MA                     500
#define MICROHID_ADDRESS_MAX                      127

#define MICROHID_STRING_INDEX_LANGUAGE            0
#define MICROHID_STRING_INDEX_MANUFACTURER        1
#define MICROHID_STRING_INDEX_PRODUCT             2
#define MICROHID_STRING_INDEX_SERIAL_NUMBER       3
#define MICROHID_STRING_LENGTH_MAX                126

#define MICROHID_ENDPOINT_DIRECTION_IN            0x80
#define MICROHID_ENDPOINT_NUMBER_MASK             0x0F
#define MICROHID_ENDPOINT0_OUT                    0x00
#define MICROHID_ENDPOINT0_IN                     0x80

#define MICROHID_KEYBOARD_REPORT_SIZE             8
#define MICROHID_MOUSE_REPORT_SIZE                5
#define MICROHID_MOUSE_BOOT_REPORT_SIZE           3
#define MICROHID_CONSUMER_REPORT_SIZE             2
//-----USB-----

static void               processHardwareEvents(MicroHID_st* _microHid);
static void               processHardwareEvent(MicroHID_st* _microHid, const MicroHID_HardwareEventEntry_st* _entry);
static void               processReset(MicroHID_st* _microHid);
static void               processSetup(MicroHID_st* _microHid, const uint8_t* _setup);
static void               processControlIn(MicroHID_st* _microHid);
static void               processControlOut(MicroHID_st* _microHid);
static void               processInterfaceIn(MicroHID_st* _microHid, uint8_t _endpointNumber);
static void               processInterfaceOut(MicroHID_st* _microHid, uint8_t _endpointNumber);
static void               processSuspend(MicroHID_st* _microHid);
static void               processResume(MicroHID_st* _microHid);
static void               processRemoteWakeup(MicroHID_st* _microHid, uint32_t _currentTime);
static void               processEventDrop(MicroHID_st* _microHid);

static bool               standardDeviceRequest(MicroHID_st* _microHid);
static bool               standardInterfaceRequest(MicroHID_st* _microHid);
static bool               standardEndpointRequest(MicroHID_st* _microHid);
static bool               classInterfaceRequest(MicroHID_st* _microHid);
static bool               getDeviceDescriptorRequest(MicroHID_st* _microHid);
static bool               getInterfaceDescriptorRequest(MicroHID_st* _microHid, uint8_t _interface);
static bool               setConfigurationRequest(MicroHID_st* _microHid);
static bool               completeControlOut(MicroHID_st* _microHid);

static void               controlSendData(MicroHID_st* _microHid, const uint8_t* _data, uint16_t _size);
static void               controlSendNextPacket(MicroHID_st* _microHid);
static void               controlReceiveData(MicroHID_st* _microHid);
static void               controlReceiveNextPacket(MicroHID_st* _microHid);
static void               controlSendStatus(MicroHID_st* _microHid);
static void               controlReceiveStatus(MicroHID_st* _microHid);
static void               controlStall(MicroHID_st* _microHid);

static bool               openInterfaceEndpoints(MicroHID_st* _microHid);
static void               closeInterfaceEndpoints(MicroHID_st* _microHid);
static void               resetInterfaces(MicroHID_st* _microHid);
static void               resetControl(MicroHID_st* _microHid);
static void               stopRemoteWakeup(MicroHID_st* _microHid);

static uint16_t           buildDeviceDescriptor(MicroHID_st* _microHid, uint8_t* _buffer);
static void               buildConfigurationDescriptor(MicroHID_st* _microHid);
static uint16_t           buildEndpointDescriptor(uint8_t* _buffer, uint8_t _endpointAddress, uint8_t _maxPacketSize, uint8_t _interval);
static uint16_t           buildStringDescriptor(const char* _string, uint8_t* _buffer, uint16_t _bufferSize);
static const char*        getString(MicroHID_st* _microHid, uint8_t _index);
static MicroHID_Result_et validateConfig(const MicroHID_Config_st* _config, bool _remoteWakeupSupported);

static uint8_t            getInterfaceByEndpoint(MicroHID_st* _microHid, uint8_t _endpointAddress);
static uint8_t            getInEndpointAddress(uint8_t _interface);
static uint8_t            getOutEndpointAddress(uint8_t _interface);
static uint8_t            selectReportId(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId);
static void               pushHardwareEvent(MicroHID_st* _microHid, MicroHID_HardwareEvent_et _type, uint8_t _endpointNumber, const uint8_t* _setup);
static void               checkHardwareResult(MicroHID_st* _microHid, MicroHID_Result_et _result);
static void               sendEvent(MicroHID_st* _microHid, MicroHID_Event_et _event, uint8_t _interface);
static void               sendError(MicroHID_st* _microHid, MicroHID_Result_et _result);
static void               writeUint16(uint8_t* _buffer, uint16_t _value);
static uint16_t           readUint16(const uint8_t* _buffer);
static uint16_t           minUint16(uint16_t _a, uint16_t _b);

void MicroHID_Init(MicroHID_st* _microHid, MicroHID_Descriptor_st* _descriptor){
	_microHid->descriptor = *_descriptor;

	_microHid->config                      = NULL;
	_microHid->state                       = MICROHID_STATE_STOPPED;
	_microHid->suspended                   = false;
	_microHid->remoteWakeupEnabled         = false;
	_microHid->remoteWakeupActive          = false;
	_microHid->remoteWakeupStartTime       = 0;
	_microHid->configurationDescriptorSize = 0;
	_microHid->eventQueueHead              = 0;
	_microHid->eventQueueTail              = 0;
	_microHid->eventDropCount              = 0;
	_microHid->eventDropCountHandled       = 0;

	for(uint16_t i = 0; i < MICROHID_CONFIGURATION_DESCRIPTOR_SIZE; i++){
		_microHid->configurationDescriptor[i] = 0;
	}

	for(uint16_t i = 0; i < MICROHID_CONTROL_BUFFER_SIZE; i++){
		_microHid->controlBuffer[i] = 0;
	}

	for(uint8_t i = 0; i < MICROHID_EVENT_QUEUE_SIZE; i++){
		_microHid->eventQueue[i].type           = MICROHID_HARDWARE_EVENT_RESET;
		_microHid->eventQueue[i].endpointNumber = 0;
		for(uint8_t j = 0; j < MICROHID_SETUP_PACKET_SIZE; j++){
			_microHid->eventQueue[i].setup[j] = 0;
		}
	}

	for(uint8_t i = 0; i < MICROHID_INTERFACE_COUNT_MAX; i++){
		_microHid->interfaces[i].hidDescriptorOffset = 0;
		for(uint8_t j = 0; j < MICROHID_ENDPOINT_SIZE_MAX; j++){
			_microHid->interfaces[i].inBuffer[j]  = 0;
			_microHid->interfaces[i].outBuffer[j] = 0;
		}
	}

	resetControl(_microHid);
	resetInterfaces(_microHid);
}

void MicroHID_Run(MicroHID_st* _microHid){
	uint32_t currentTime = _microHid->descriptor.getTick();

	processHardwareEvents(_microHid);
	processRemoteWakeup(_microHid, currentTime);
	processEventDrop(_microHid);
}

MicroHID_Result_et MicroHID_Start(MicroHID_st* _microHid, const MicroHID_Config_st* _config){
	if(_microHid->state != MICROHID_STATE_STOPPED){
		return MICROHID_RESULT_BUSY;
	}

	MicroHID_Result_et result = validateConfig(_config, _microHid->descriptor.setRemoteWakeup != NULL);
	if(result != MICROHID_RESULT_OK){
		return result;
	}

	_microHid->config              = _config;
	_microHid->suspended           = false;
	_microHid->remoteWakeupEnabled = false;
	_microHid->eventQueueTail      = _microHid->eventQueueHead;
	resetControl(_microHid);
	resetInterfaces(_microHid);
	buildConfigurationDescriptor(_microHid);

	result = _microHid->descriptor.setConnection(_microHid, true);
	if(result != MICROHID_RESULT_OK){
		_microHid->config = NULL;
		return result;
	}

	_microHid->state = MICROHID_STATE_POWERED;

	return MICROHID_RESULT_OK;
}

void MicroHID_Stop(MicroHID_st* _microHid){
	if(_microHid->state == MICROHID_STATE_STOPPED){
		return;
	}

	bool wasConfigured = (_microHid->state == MICROHID_STATE_CONFIGURED);

	(void)_microHid->descriptor.setConnection(_microHid, false);
	if(wasConfigured){
		closeInterfaceEndpoints(_microHid);
	}
	_microHid->descriptor.closeEndpoint(_microHid, MICROHID_ENDPOINT0_OUT);
	_microHid->descriptor.closeEndpoint(_microHid, MICROHID_ENDPOINT0_IN);
	stopRemoteWakeup(_microHid);

	_microHid->eventQueueTail      = _microHid->eventQueueHead;
	_microHid->config              = NULL;
	_microHid->suspended           = false;
	_microHid->remoteWakeupEnabled = false;
	resetControl(_microHid);
	resetInterfaces(_microHid);

	_microHid->state = MICROHID_STATE_STOPPED;

	if(wasConfigured){
		sendEvent(_microHid, MICROHID_EVENT_UNCONFIGURED, MICROHID_INTERFACE_NONE);
	}
}

void MicroHID_SetEventCallback(MicroHID_st* _microHid, MicroHID_EventCallback _callback, void* _context){
	_microHid->descriptor.eventCallback = _callback;
	_microHid->descriptor.context       = _context;
}

void MicroHID_SetGetReportCallback(MicroHID_st* _microHid, MicroHID_GetReportCallback _callback, void* _context){
	_microHid->descriptor.getReportCallback = _callback;
	_microHid->descriptor.context           = _context;
}

void MicroHID_SetSetReportCallback(MicroHID_st* _microHid, MicroHID_SetReportCallback _callback, void* _context){
	_microHid->descriptor.setReportCallback = _callback;
	_microHid->descriptor.context           = _context;
}

void MicroHID_SetErrorCallback(MicroHID_st* _microHid, MicroHID_ErrorCallback _callback, void* _context){
	_microHid->descriptor.errorCallback = _callback;
	_microHid->descriptor.context       = _context;
}

bool MicroHID_IsConfigured(MicroHID_st* _microHid){
	return _microHid->state == MICROHID_STATE_CONFIGURED;
}

bool MicroHID_IsSuspended(MicroHID_st* _microHid){
	return _microHid->suspended;
}

bool MicroHID_IsReady(MicroHID_st* _microHid, uint8_t _interface){
	if((_microHid->state != MICROHID_STATE_CONFIGURED) || _microHid->suspended){
		return false;
	}

	if(_interface >= _microHid->config->interfaceCount){
		return false;
	}

	MicroHID_InterfaceState_st* interfaceState = &_microHid->interfaces[_interface];

	return !interfaceState->inBusy && !interfaceState->inHalted;
}

MicroHID_ProtocolMode_et MicroHID_GetProtocolMode(MicroHID_st* _microHid, uint8_t _interface){
	if((_microHid->config == NULL) || (_interface >= _microHid->config->interfaceCount)){
		return MICROHID_PROTOCOL_MODE_REPORT;
	}

	return _microHid->interfaces[_interface].protocolMode;
}

uint8_t MicroHID_GetIdleRate(MicroHID_st* _microHid, uint8_t _interface){
	if((_microHid->config == NULL) || (_interface >= _microHid->config->interfaceCount)){
		return 0;
	}

	return _microHid->interfaces[_interface].idleRate;
}

MicroHID_Result_et MicroHID_SendReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, const uint8_t* _data, uint16_t _size){
	if((_microHid->config == NULL) || (_interface >= _microHid->config->interfaceCount)){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	const MicroHID_InterfaceConfig_st* interfaceConfig = &_microHid->config->interfaces[_interface];
	MicroHID_InterfaceState_st*        interfaceState  = &_microHid->interfaces[_interface];
	uint16_t                           reportIdSize    = (_reportId != 0) ? 1 : 0;

	if(((_data == NULL) && (_size != 0)) || ((_size + reportIdSize) > interfaceConfig->inEndpointSize)){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	if((_microHid->state != MICROHID_STATE_CONFIGURED) || _microHid->suspended){
		return MICROHID_RESULT_ERROR_NOT_READY;
	}

	if(interfaceState->inBusy || interfaceState->inHalted){
		return MICROHID_RESULT_BUSY;
	}

	if(reportIdSize != 0){
		interfaceState->inBuffer[0] = _reportId;
	}
	for(uint16_t i = 0; i < _size; i++){
		interfaceState->inBuffer[reportIdSize + i] = _data[i];
	}

	MicroHID_Result_et result = _microHid->descriptor.transmit(_microHid, getInEndpointAddress(_interface), interfaceState->inBuffer, (uint16_t)(_size + reportIdSize));
	if(result != MICROHID_RESULT_OK){
		return result;
	}

	interfaceState->inBusy = true;

	return MICROHID_RESULT_OK;
}

MicroHID_Result_et MicroHID_SendKeyboardReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, uint8_t _modifier, const uint8_t* _keycodes){
	uint8_t report[MICROHID_KEYBOARD_REPORT_SIZE];

	report[0] = _modifier;
	report[1] = 0;
	for(uint8_t i = 0; i < MICROHID_KEYBOARD_KEY_COUNT; i++){
		report[2 + i] = (_keycodes != NULL) ? _keycodes[i] : MICROHID_KEY_NONE;
	}

	return MicroHID_SendReport(_microHid, _interface, selectReportId(_microHid, _interface, _reportId), report, sizeof(report));
}

MicroHID_Result_et MicroHID_SendMouseReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, uint8_t _buttons, int8_t _x, int8_t _y, int8_t _wheel, int8_t _pan){
	uint8_t  report[MICROHID_MOUSE_REPORT_SIZE];
	uint16_t size = MICROHID_MOUSE_REPORT_SIZE;

	report[0] = _buttons;
	report[1] = (uint8_t)_x;
	report[2] = (uint8_t)_y;
	report[3] = (uint8_t)_wheel;
	report[4] = (uint8_t)_pan;

	if(MicroHID_GetProtocolMode(_microHid, _interface) == MICROHID_PROTOCOL_MODE_BOOT){
		size = MICROHID_MOUSE_BOOT_REPORT_SIZE;
	}

	return MicroHID_SendReport(_microHid, _interface, selectReportId(_microHid, _interface, _reportId), report, size);
}

MicroHID_Result_et MicroHID_SendConsumerReport(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId, uint16_t _usage){
	uint8_t report[MICROHID_CONSUMER_REPORT_SIZE];

	writeUint16(report, _usage);

	return MicroHID_SendReport(_microHid, _interface, _reportId, report, sizeof(report));
}

MicroHID_Result_et MicroHID_RemoteWakeup(MicroHID_st* _microHid){
	if((_microHid->descriptor.setRemoteWakeup == NULL) || !_microHid->suspended || !_microHid->remoteWakeupEnabled){
		return MICROHID_RESULT_ERROR_NOT_READY;
	}

	if(_microHid->remoteWakeupActive){
		return MICROHID_RESULT_BUSY;
	}

	_microHid->descriptor.setRemoteWakeup(_microHid, true);
	_microHid->remoteWakeupStartTime = _microHid->descriptor.getTick();
	_microHid->remoteWakeupActive    = true;

	return MICROHID_RESULT_OK;
}

void MicroHID_ResetFromISR(MicroHID_st* _microHid){
	pushHardwareEvent(_microHid, MICROHID_HARDWARE_EVENT_RESET, 0, NULL);
}

void MicroHID_SetupFromISR(MicroHID_st* _microHid, const uint8_t* _setup){
	pushHardwareEvent(_microHid, MICROHID_HARDWARE_EVENT_SETUP, 0, _setup);
}

void MicroHID_DataInFromISR(MicroHID_st* _microHid, uint8_t _endpointNumber){
	pushHardwareEvent(_microHid, MICROHID_HARDWARE_EVENT_DATA_IN, _endpointNumber, NULL);
}

void MicroHID_DataOutFromISR(MicroHID_st* _microHid, uint8_t _endpointNumber){
	pushHardwareEvent(_microHid, MICROHID_HARDWARE_EVENT_DATA_OUT, _endpointNumber, NULL);
}

void MicroHID_SuspendFromISR(MicroHID_st* _microHid){
	pushHardwareEvent(_microHid, MICROHID_HARDWARE_EVENT_SUSPEND, 0, NULL);
}

void MicroHID_ResumeFromISR(MicroHID_st* _microHid){
	pushHardwareEvent(_microHid, MICROHID_HARDWARE_EVENT_RESUME, 0, NULL);
}

//-----Hardware events-----
static void processHardwareEvents(MicroHID_st* _microHid){
	while(_microHid->eventQueueTail != _microHid->eventQueueHead){
		uint8_t                        tail = _microHid->eventQueueTail;
		MicroHID_HardwareEventEntry_st entry;

		entry.type           = _microHid->eventQueue[tail].type;
		entry.endpointNumber = _microHid->eventQueue[tail].endpointNumber;
		for(uint8_t i = 0; i < MICROHID_SETUP_PACKET_SIZE; i++){
			entry.setup[i] = _microHid->eventQueue[tail].setup[i];
		}

		_microHid->eventQueueTail = (uint8_t)((tail + 1) % MICROHID_EVENT_QUEUE_SIZE);

		if(_microHid->state != MICROHID_STATE_STOPPED){
			processHardwareEvent(_microHid, &entry);
		}
	}
}

static void processHardwareEvent(MicroHID_st* _microHid, const MicroHID_HardwareEventEntry_st* _entry){
	switch(_entry->type){
	case MICROHID_HARDWARE_EVENT_RESET:{
		processReset(_microHid);
		break;
	}

	case MICROHID_HARDWARE_EVENT_SETUP:{
		processSetup(_microHid, _entry->setup);
		break;
	}

	case MICROHID_HARDWARE_EVENT_DATA_IN:{
		if(_entry->endpointNumber == 0){
			processControlIn(_microHid);
		}
		else{
			processInterfaceIn(_microHid, _entry->endpointNumber);
		}
		break;
	}

	case MICROHID_HARDWARE_EVENT_DATA_OUT:{
		if(_entry->endpointNumber == 0){
			processControlOut(_microHid);
		}
		else{
			processInterfaceOut(_microHid, _entry->endpointNumber);
		}
		break;
	}

	case MICROHID_HARDWARE_EVENT_SUSPEND:{
		processSuspend(_microHid);
		break;
	}

	case MICROHID_HARDWARE_EVENT_RESUME:{
		processResume(_microHid);
		break;
	}

	default: break;
	}
}

static void processReset(MicroHID_st* _microHid){
	bool wasConfigured = (_microHid->state == MICROHID_STATE_CONFIGURED);

	if(wasConfigured){
		closeInterfaceEndpoints(_microHid);
	}
	stopRemoteWakeup(_microHid);
	resetControl(_microHid);
	resetInterfaces(_microHid);
	_microHid->suspended           = false;
	_microHid->remoteWakeupEnabled = false;

	checkHardwareResult(_microHid, _microHid->descriptor.openEndpoint(_microHid, MICROHID_ENDPOINT0_OUT, MICROHID_ENDPOINT_TYPE_CONTROL, MICROHID_ENDPOINT0_SIZE));
	checkHardwareResult(_microHid, _microHid->descriptor.openEndpoint(_microHid, MICROHID_ENDPOINT0_IN, MICROHID_ENDPOINT_TYPE_CONTROL, MICROHID_ENDPOINT0_SIZE));

	_microHid->state = MICROHID_STATE_DEFAULT;

	if(wasConfigured){
		sendEvent(_microHid, MICROHID_EVENT_UNCONFIGURED, MICROHID_INTERFACE_NONE);
	}
	sendEvent(_microHid, MICROHID_EVENT_RESET, MICROHID_INTERFACE_NONE);
}

static void processSetup(MicroHID_st* _microHid, const uint8_t* _setup){
	MicroHID_SetupPacket_st* setup   = &_microHid->control.setup;
	bool                     handled = false;

	resetControl(_microHid);
	setup->requestType = _setup[0];
	setup->request     = _setup[1];
	setup->value       = readUint16(&_setup[2]);
	setup->index       = readUint16(&_setup[4]);
	setup->length      = readUint16(&_setup[6]);

	uint8_t type      = setup->requestType & MICROHID_SETUP_TYPE_MASK;
	uint8_t recipient = setup->requestType & MICROHID_SETUP_RECIPIENT_MASK;

	if(type == MICROHID_SETUP_TYPE_STANDARD){
		switch(recipient){
		case MICROHID_SETUP_RECIPIENT_DEVICE:{
			handled = standardDeviceRequest(_microHid);
			break;
		}

		case MICROHID_SETUP_RECIPIENT_INTERFACE:{
			handled = standardInterfaceRequest(_microHid);
			break;
		}

		case MICROHID_SETUP_RECIPIENT_ENDPOINT:{
			handled = standardEndpointRequest(_microHid);
			break;
		}

		default: break;
		}
	}
	else if((type == MICROHID_SETUP_TYPE_CLASS) && (recipient == MICROHID_SETUP_RECIPIENT_INTERFACE)){
		handled = classInterfaceRequest(_microHid);
	}

	if(!handled){
		controlStall(_microHid);
	}
}

static void processControlIn(MicroHID_st* _microHid){
	MicroHID_Control_st* control = &_microHid->control;

	switch(control->stage){
	case MICROHID_CONTROL_STAGE_DATA_IN:{
		if((control->remaining > 0) || control->zeroLengthPacket){
			controlSendNextPacket(_microHid);
		}
		else{
			controlReceiveStatus(_microHid);
		}
		break;
	}

	case MICROHID_CONTROL_STAGE_STATUS_IN:{
		control->stage = MICROHID_CONTROL_STAGE_IDLE;
		break;
	}

	default: break;
	}
}

static void processControlOut(MicroHID_st* _microHid){
	MicroHID_Control_st* control = &_microHid->control;

	switch(control->stage){
	case MICROHID_CONTROL_STAGE_DATA_OUT:{
		uint16_t size = minUint16(_microHid->descriptor.getReceivedSize(_microHid, MICROHID_ENDPOINT0_OUT), control->remaining);

		control->transferred = (uint16_t)(control->transferred + size);
		control->remaining   = (uint16_t)(control->remaining - size);

		if((control->remaining > 0) && (size == MICROHID_ENDPOINT0_SIZE)){
			controlReceiveNextPacket(_microHid);
		}
		else if(completeControlOut(_microHid)){
			controlSendStatus(_microHid);
		}
		else{
			controlStall(_microHid);
		}
		break;
	}

	case MICROHID_CONTROL_STAGE_STATUS_OUT:{
		control->stage = MICROHID_CONTROL_STAGE_IDLE;
		break;
	}

	default: break;
	}
}

static void processInterfaceIn(MicroHID_st* _microHid, uint8_t _endpointNumber){
	uint8_t interface = (uint8_t)(_endpointNumber - 1);

	if((_microHid->state != MICROHID_STATE_CONFIGURED) || (interface >= _microHid->config->interfaceCount)){
		return;
	}

	_microHid->interfaces[interface].inBusy = false;

	sendEvent(_microHid, MICROHID_EVENT_REPORT_SENT, interface);
}

static void processInterfaceOut(MicroHID_st* _microHid, uint8_t _endpointNumber){
	uint8_t interface = (uint8_t)(_endpointNumber - 1);

	if((_microHid->state != MICROHID_STATE_CONFIGURED) || (interface >= _microHid->config->interfaceCount)){
		return;
	}

	const MicroHID_InterfaceConfig_st* interfaceConfig = &_microHid->config->interfaces[interface];
	MicroHID_InterfaceState_st*        interfaceState  = &_microHid->interfaces[interface];

	if(interfaceConfig->outEndpointSize == 0){
		return;
	}

	uint16_t size = minUint16(_microHid->descriptor.getReceivedSize(_microHid, getOutEndpointAddress(interface)), interfaceConfig->outEndpointSize);

	if(_microHid->descriptor.setReportCallback != NULL){
		_microHid->descriptor.setReportCallback(_microHid, interface, MICROHID_REPORT_TYPE_OUTPUT, 0, interfaceState->outBuffer, size);
	}

	if(_microHid->state == MICROHID_STATE_CONFIGURED){
		checkHardwareResult(_microHid, _microHid->descriptor.receive(_microHid, getOutEndpointAddress(interface), interfaceState->outBuffer, interfaceConfig->outEndpointSize));
	}
}

static void processSuspend(MicroHID_st* _microHid){
	if(_microHid->suspended){
		return;
	}

	_microHid->suspended = true;

	sendEvent(_microHid, MICROHID_EVENT_SUSPEND, MICROHID_INTERFACE_NONE);
}

static void processResume(MicroHID_st* _microHid){
	if(!_microHid->suspended){
		return;
	}

	_microHid->suspended = false;

	sendEvent(_microHid, MICROHID_EVENT_RESUME, MICROHID_INTERFACE_NONE);
}

static void processRemoteWakeup(MicroHID_st* _microHid, uint32_t _currentTime){
	if(!_microHid->remoteWakeupActive){
		return;
	}

	if((_currentTime - _microHid->remoteWakeupStartTime) >= MICROHID_REMOTE_WAKEUP_TIME_MS){
		stopRemoteWakeup(_microHid);
	}
}

static void processEventDrop(MicroHID_st* _microHid){
	uint8_t eventDropCount = _microHid->eventDropCount;

	if(eventDropCount == _microHid->eventDropCountHandled){
		return;
	}

	_microHid->eventDropCountHandled = eventDropCount;

	sendError(_microHid, MICROHID_RESULT_ERROR_OVERFLOW);
}
//-----Hardware events-----



//-----Requests-----
static bool standardDeviceRequest(MicroHID_st* _microHid){
	MicroHID_SetupPacket_st* setup   = &_microHid->control.setup;
	uint8_t*                 buffer  = _microHid->controlBuffer;
	bool                     handled = false;

	switch(setup->request){
	case MICROHID_REQUEST_GET_STATUS:{
		buffer[0] = 0;
		buffer[1] = 0;
		if(_microHid->config->selfPowered){
			buffer[0] |= MICROHID_STATUS_SELF_POWERED;
		}
		if(_microHid->remoteWakeupEnabled){
			buffer[0] |= MICROHID_STATUS_REMOTE_WAKEUP;
		}
		controlSendData(_microHid, buffer, 2);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_CLEAR_FEATURE:{
		if(setup->value == MICROHID_FEATURE_DEVICE_REMOTE_WAKEUP){
			_microHid->remoteWakeupEnabled = false;
			controlSendStatus(_microHid);
			handled = true;
		}
		break;
	}

	case MICROHID_REQUEST_SET_FEATURE:{
		if((setup->value == MICROHID_FEATURE_DEVICE_REMOTE_WAKEUP) && _microHid->config->remoteWakeup){
			_microHid->remoteWakeupEnabled = true;
			controlSendStatus(_microHid);
			handled = true;
		}
		break;
	}

	case MICROHID_REQUEST_SET_ADDRESS:{
		if(setup->value <= MICROHID_ADDRESS_MAX){
			uint8_t address = (uint8_t)setup->value;

			_microHid->descriptor.setAddress(_microHid, address);
			controlSendStatus(_microHid);
			handled = true;

			_microHid->state = (address != 0) ? MICROHID_STATE_ADDRESSED : MICROHID_STATE_DEFAULT;
		}
		break;
	}

	case MICROHID_REQUEST_GET_DESCRIPTOR:{
		handled = getDeviceDescriptorRequest(_microHid);
		break;
	}

	case MICROHID_REQUEST_GET_CONFIGURATION:{
		buffer[0] = (_microHid->state == MICROHID_STATE_CONFIGURED) ? MICROHID_CONFIGURATION_VALUE : 0;
		controlSendData(_microHid, buffer, 1);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_SET_CONFIGURATION:{
		handled = setConfigurationRequest(_microHid);
		break;
	}

	default: break;
	}

	return handled;
}

static bool standardInterfaceRequest(MicroHID_st* _microHid){
	MicroHID_SetupPacket_st* setup     = &_microHid->control.setup;
	uint8_t*                 buffer    = _microHid->controlBuffer;
	uint8_t                  interface = (uint8_t)(setup->index & 0xFF);
	bool                     handled   = false;

	if(interface >= _microHid->config->interfaceCount){
		return false;
	}

	switch(setup->request){
	case MICROHID_REQUEST_GET_STATUS:{
		buffer[0] = 0;
		buffer[1] = 0;
		controlSendData(_microHid, buffer, 2);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_GET_INTERFACE:{
		if(_microHid->state == MICROHID_STATE_CONFIGURED){
			buffer[0] = 0;
			controlSendData(_microHid, buffer, 1);
			handled = true;
		}
		break;
	}

	case MICROHID_REQUEST_SET_INTERFACE:{
		if((_microHid->state == MICROHID_STATE_CONFIGURED) && (setup->value == 0)){
			controlSendStatus(_microHid);
			handled = true;
		}
		break;
	}

	case MICROHID_REQUEST_GET_DESCRIPTOR:{
		handled = getInterfaceDescriptorRequest(_microHid, interface);
		break;
	}

	default: break;
	}

	return handled;
}

static bool standardEndpointRequest(MicroHID_st* _microHid){
	MicroHID_SetupPacket_st* setup           = &_microHid->control.setup;
	uint8_t*                 buffer          = _microHid->controlBuffer;
	uint8_t                  endpointAddress = (uint8_t)(setup->index & 0xFF);
	bool                     handled         = false;

	if((endpointAddress & MICROHID_ENDPOINT_NUMBER_MASK) == 0){
		switch(setup->request){
		case MICROHID_REQUEST_GET_STATUS:{
			buffer[0] = 0;
			buffer[1] = 0;
			controlSendData(_microHid, buffer, 2);
			handled = true;
			break;
		}

		case MICROHID_REQUEST_CLEAR_FEATURE:
		case MICROHID_REQUEST_SET_FEATURE:{
			if(setup->value == MICROHID_FEATURE_ENDPOINT_HALT){
				controlSendStatus(_microHid);
				handled = true;
			}
			break;
		}

		default: break;
		}

		return handled;
	}

	if(_microHid->state != MICROHID_STATE_CONFIGURED){
		return false;
	}

	uint8_t interface = getInterfaceByEndpoint(_microHid, endpointAddress);
	if(interface == MICROHID_INTERFACE_NONE){
		return false;
	}

	MicroHID_InterfaceState_st* interfaceState = &_microHid->interfaces[interface];
	bool                        isIn           = (endpointAddress & MICROHID_ENDPOINT_DIRECTION_IN) != 0;

	switch(setup->request){
	case MICROHID_REQUEST_GET_STATUS:{
		bool halted = isIn ? interfaceState->inHalted : interfaceState->outHalted;

		buffer[0] = halted ? MICROHID_STATUS_ENDPOINT_HALT : 0;
		buffer[1] = 0;
		controlSendData(_microHid, buffer, 2);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_CLEAR_FEATURE:{
		if(setup->value != MICROHID_FEATURE_ENDPOINT_HALT){
			break;
		}

		_microHid->descriptor.setStall(_microHid, endpointAddress, false);
		if(isIn){
			interfaceState->inHalted = false;
			interfaceState->inBusy   = false;
		}
		else{
			const MicroHID_InterfaceConfig_st* interfaceConfig = &_microHid->config->interfaces[interface];

			interfaceState->outHalted = false;
			checkHardwareResult(_microHid, _microHid->descriptor.receive(_microHid, endpointAddress, interfaceState->outBuffer, interfaceConfig->outEndpointSize));
		}
		controlSendStatus(_microHid);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_SET_FEATURE:{
		if(setup->value != MICROHID_FEATURE_ENDPOINT_HALT){
			break;
		}

		_microHid->descriptor.setStall(_microHid, endpointAddress, true);
		if(isIn){
			interfaceState->inHalted = true;
		}
		else{
			interfaceState->outHalted = true;
		}
		controlSendStatus(_microHid);
		handled = true;
		break;
	}

	default: break;
	}

	return handled;
}

static bool classInterfaceRequest(MicroHID_st* _microHid){
	MicroHID_SetupPacket_st* setup     = &_microHid->control.setup;
	uint8_t*                 buffer    = _microHid->controlBuffer;
	uint8_t                  interface = (uint8_t)(setup->index & 0xFF);
	bool                     handled   = false;

	if(interface >= _microHid->config->interfaceCount){
		return false;
	}

	MicroHID_InterfaceState_st* interfaceState = &_microHid->interfaces[interface];
	uint8_t                     reportType     = (uint8_t)(setup->value >> 8);
	uint8_t                     reportId       = (uint8_t)(setup->value & 0xFF);

	switch(setup->request){
	case MICROHID_REQUEST_HID_GET_REPORT:{
		if((_microHid->descriptor.getReportCallback == NULL) || (reportType < MICROHID_REPORT_TYPE_INPUT) || (reportType > MICROHID_REPORT_TYPE_FEATURE)){
			break;
		}

		uint16_t bufferSize = minUint16(setup->length, MICROHID_CONTROL_BUFFER_SIZE);
		uint16_t size       = _microHid->descriptor.getReportCallback(_microHid, interface, (MicroHID_ReportType_et)reportType, reportId, buffer, bufferSize);

		if((size != 0) && (size <= bufferSize)){
			controlSendData(_microHid, buffer, size);
			handled = true;
		}
		break;
	}

	case MICROHID_REQUEST_HID_GET_IDLE:{
		buffer[0] = interfaceState->idleRate;
		controlSendData(_microHid, buffer, 1);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_HID_GET_PROTOCOL:{
		buffer[0] = (uint8_t)interfaceState->protocolMode;
		controlSendData(_microHid, buffer, 1);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_HID_SET_REPORT:{
		if((setup->length > MICROHID_CONTROL_BUFFER_SIZE) || (reportType < MICROHID_REPORT_TYPE_INPUT) || (reportType > MICROHID_REPORT_TYPE_FEATURE)){
			break;
		}

		if(setup->length == 0){
			(void)completeControlOut(_microHid);
			controlSendStatus(_microHid);
		}
		else{
			controlReceiveData(_microHid);
		}
		handled = true;
		break;
	}

	case MICROHID_REQUEST_HID_SET_IDLE:{
		interfaceState->idleRate = (uint8_t)(setup->value >> 8);
		controlSendStatus(_microHid);
		handled = true;
		break;
	}

	case MICROHID_REQUEST_HID_SET_PROTOCOL:{
		if(setup->value > MICROHID_PROTOCOL_MODE_REPORT){
			break;
		}

		MicroHID_ProtocolMode_et protocolMode = (MicroHID_ProtocolMode_et)setup->value;
		bool                     changed      = (protocolMode != interfaceState->protocolMode);

		interfaceState->protocolMode = protocolMode;
		controlSendStatus(_microHid);
		handled = true;

		if(changed){
			sendEvent(_microHid, MICROHID_EVENT_PROTOCOL_CHANGED, interface);
		}
		break;
	}

	default: break;
	}

	return handled;
}

static bool getDeviceDescriptorRequest(MicroHID_st* _microHid){
	MicroHID_SetupPacket_st* setup   = &_microHid->control.setup;
	uint8_t*                 buffer  = _microHid->controlBuffer;
	uint8_t                  type    = (uint8_t)(setup->value >> 8);
	uint8_t                  index   = (uint8_t)(setup->value & 0xFF);
	bool                     handled = false;

	switch(type){
	case MICROHID_DESCRIPTOR_TYPE_DEVICE:{
		controlSendData(_microHid, buffer, buildDeviceDescriptor(_microHid, buffer));
		handled = true;
		break;
	}

	case MICROHID_DESCRIPTOR_TYPE_CONFIGURATION:{
		controlSendData(_microHid, _microHid->configurationDescriptor, _microHid->configurationDescriptorSize);
		handled = true;
		break;
	}

	case MICROHID_DESCRIPTOR_TYPE_STRING:{
		if(index == MICROHID_STRING_INDEX_LANGUAGE){
			buffer[0] = 4;
			buffer[1] = MICROHID_DESCRIPTOR_TYPE_STRING;
			writeUint16(&buffer[2], MICROHID_LANGUAGE_ID_ENGLISH_US);
			controlSendData(_microHid, buffer, 4);
			handled = true;
			break;
		}

		const char* string = getString(_microHid, index);
		if(string != NULL){
			controlSendData(_microHid, buffer, buildStringDescriptor(string, buffer, MICROHID_CONTROL_BUFFER_SIZE));
			handled = true;
		}
		break;
	}

	default: break;
	}

	return handled;
}

static bool getInterfaceDescriptorRequest(MicroHID_st* _microHid, uint8_t _interface){
	const MicroHID_InterfaceConfig_st* interfaceConfig = &_microHid->config->interfaces[_interface];
	uint8_t                            type            = (uint8_t)(_microHid->control.setup.value >> 8);
	bool                               handled         = false;

	switch(type){
	case MICROHID_DESCRIPTOR_TYPE_HID:{
		controlSendData(_microHid, &_microHid->configurationDescriptor[_microHid->interfaces[_interface].hidDescriptorOffset], MICROHID_HID_DESCRIPTOR_SIZE);
		handled = true;
		break;
	}

	case MICROHID_DESCRIPTOR_TYPE_REPORT:{
		controlSendData(_microHid, interfaceConfig->reportDescriptor, interfaceConfig->reportDescriptorSize);
		handled = true;
		break;
	}

	default: break;
	}

	return handled;
}

static bool setConfigurationRequest(MicroHID_st* _microHid){
	uint16_t value         = _microHid->control.setup.value;
	bool     wasConfigured = (_microHid->state == MICROHID_STATE_CONFIGURED);

	if((_microHid->state != MICROHID_STATE_ADDRESSED) && !wasConfigured){
		return false;
	}

	if((value != 0) && (value != MICROHID_CONFIGURATION_VALUE)){
		return false;
	}

	if(wasConfigured){
		closeInterfaceEndpoints(_microHid);
	}
	resetInterfaces(_microHid);

	if(value == 0){
		controlSendStatus(_microHid);

		_microHid->state = MICROHID_STATE_ADDRESSED;

		if(wasConfigured){
			sendEvent(_microHid, MICROHID_EVENT_UNCONFIGURED, MICROHID_INTERFACE_NONE);
		}
		return true;
	}

	if(!openInterfaceEndpoints(_microHid)){
		closeInterfaceEndpoints(_microHid);
		sendError(_microHid, MICROHID_RESULT_ERROR_HARDWARE);

		_microHid->state = MICROHID_STATE_ADDRESSED;

		if(wasConfigured){
			sendEvent(_microHid, MICROHID_EVENT_UNCONFIGURED, MICROHID_INTERFACE_NONE);
		}
		return false;
	}

	controlSendStatus(_microHid);

	_microHid->state = MICROHID_STATE_CONFIGURED;

	sendEvent(_microHid, MICROHID_EVENT_CONFIGURED, MICROHID_INTERFACE_NONE);

	return true;
}

static bool completeControlOut(MicroHID_st* _microHid){
	MicroHID_SetupPacket_st* setup = &_microHid->control.setup;

	if(((setup->requestType & MICROHID_SETUP_TYPE_MASK) != MICROHID_SETUP_TYPE_CLASS) || (setup->request != MICROHID_REQUEST_HID_SET_REPORT)){
		return false;
	}

	if(_microHid->descriptor.setReportCallback != NULL){
		uint8_t interface  = (uint8_t)(setup->index & 0xFF);
		uint8_t reportType = (uint8_t)(setup->value >> 8);
		uint8_t reportId   = (uint8_t)(setup->value & 0xFF);

		_microHid->descriptor.setReportCallback(_microHid, interface, (MicroHID_ReportType_et)reportType, reportId, _microHid->controlBuffer, _microHid->control.transferred);
	}

	return true;
}
//-----Requests-----



//-----Control transfer-----
static void controlSendData(MicroHID_st* _microHid, const uint8_t* _data, uint16_t _size){
	MicroHID_Control_st* control = &_microHid->control;

	if(control->setup.length == 0){
		controlSendStatus(_microHid);
		return;
	}

	control->data             = _data;
	control->remaining        = minUint16(_size, control->setup.length);
	control->transferred      = 0;
	control->zeroLengthPacket = (control->remaining < control->setup.length) && ((control->remaining % MICROHID_ENDPOINT0_SIZE) == 0);

	controlSendNextPacket(_microHid);
}

static void controlSendNextPacket(MicroHID_st* _microHid){
	MicroHID_Control_st* control    = &_microHid->control;
	uint16_t             packetSize = minUint16(control->remaining, MICROHID_ENDPOINT0_SIZE);

	checkHardwareResult(_microHid, _microHid->descriptor.transmit(_microHid, MICROHID_ENDPOINT0_IN, &control->data[control->transferred], packetSize));

	control->transferred = (uint16_t)(control->transferred + packetSize);
	control->remaining   = (uint16_t)(control->remaining - packetSize);
	if(packetSize < MICROHID_ENDPOINT0_SIZE){
		control->zeroLengthPacket = false;
	}

	control->stage = MICROHID_CONTROL_STAGE_DATA_IN;
}

static void controlReceiveData(MicroHID_st* _microHid){
	MicroHID_Control_st* control = &_microHid->control;

	control->data        = NULL;
	control->remaining   = control->setup.length;
	control->transferred = 0;

	controlReceiveNextPacket(_microHid);
}

static void controlReceiveNextPacket(MicroHID_st* _microHid){
	MicroHID_Control_st* control = &_microHid->control;

	checkHardwareResult(_microHid, _microHid->descriptor.receive(_microHid, MICROHID_ENDPOINT0_OUT, &_microHid->controlBuffer[control->transferred], minUint16(control->remaining, MICROHID_ENDPOINT0_SIZE)));

	control->stage = MICROHID_CONTROL_STAGE_DATA_OUT;
}

static void controlSendStatus(MicroHID_st* _microHid){
	checkHardwareResult(_microHid, _microHid->descriptor.transmit(_microHid, MICROHID_ENDPOINT0_IN, _microHid->controlBuffer, 0));

	_microHid->control.stage = MICROHID_CONTROL_STAGE_STATUS_IN;
}

static void controlReceiveStatus(MicroHID_st* _microHid){
	checkHardwareResult(_microHid, _microHid->descriptor.receive(_microHid, MICROHID_ENDPOINT0_OUT, _microHid->controlBuffer, 0));

	_microHid->control.stage = MICROHID_CONTROL_STAGE_STATUS_OUT;
}

static void controlStall(MicroHID_st* _microHid){
	_microHid->descriptor.setStall(_microHid, MICROHID_ENDPOINT0_IN, true);
	_microHid->descriptor.setStall(_microHid, MICROHID_ENDPOINT0_OUT, true);

	_microHid->control.stage = MICROHID_CONTROL_STAGE_IDLE;
}
//-----Control transfer-----



//-----Endpoints and state-----
static bool openInterfaceEndpoints(MicroHID_st* _microHid){
	for(uint8_t i = 0; i < _microHid->config->interfaceCount; i++){
		const MicroHID_InterfaceConfig_st* interfaceConfig = &_microHid->config->interfaces[i];
		MicroHID_InterfaceState_st*        interfaceState  = &_microHid->interfaces[i];

		if(_microHid->descriptor.openEndpoint(_microHid, getInEndpointAddress(i), MICROHID_ENDPOINT_TYPE_INTERRUPT, interfaceConfig->inEndpointSize) != MICROHID_RESULT_OK){
			return false;
		}

		if(interfaceConfig->outEndpointSize == 0){
			continue;
		}

		if(_microHid->descriptor.openEndpoint(_microHid, getOutEndpointAddress(i), MICROHID_ENDPOINT_TYPE_INTERRUPT, interfaceConfig->outEndpointSize) != MICROHID_RESULT_OK){
			return false;
		}

		if(_microHid->descriptor.receive(_microHid, getOutEndpointAddress(i), interfaceState->outBuffer, interfaceConfig->outEndpointSize) != MICROHID_RESULT_OK){
			return false;
		}
	}

	return true;
}

static void closeInterfaceEndpoints(MicroHID_st* _microHid){
	for(uint8_t i = 0; i < _microHid->config->interfaceCount; i++){
		_microHid->descriptor.closeEndpoint(_microHid, getInEndpointAddress(i));
		if(_microHid->config->interfaces[i].outEndpointSize != 0){
			_microHid->descriptor.closeEndpoint(_microHid, getOutEndpointAddress(i));
		}
	}
}

static void resetInterfaces(MicroHID_st* _microHid){
	for(uint8_t i = 0; i < MICROHID_INTERFACE_COUNT_MAX; i++){
		_microHid->interfaces[i].protocolMode = MICROHID_PROTOCOL_MODE_REPORT;
		_microHid->interfaces[i].idleRate     = 0;
		_microHid->interfaces[i].inBusy       = false;
		_microHid->interfaces[i].inHalted     = false;
		_microHid->interfaces[i].outHalted    = false;
	}
}

static void resetControl(MicroHID_st* _microHid){
	MicroHID_Control_st* control = &_microHid->control;

	control->setup.requestType = 0;
	control->setup.request     = 0;
	control->setup.value       = 0;
	control->setup.index       = 0;
	control->setup.length      = 0;
	control->data              = NULL;
	control->remaining         = 0;
	control->transferred       = 0;
	control->zeroLengthPacket  = false;

	control->stage = MICROHID_CONTROL_STAGE_IDLE;
}

static void stopRemoteWakeup(MicroHID_st* _microHid){
	if(!_microHid->remoteWakeupActive){
		return;
	}

	_microHid->descriptor.setRemoteWakeup(_microHid, false);

	_microHid->remoteWakeupActive = false;
}
//-----Endpoints and state-----



//-----Descriptors-----
static uint16_t buildDeviceDescriptor(MicroHID_st* _microHid, uint8_t* _buffer){
	const MicroHID_Config_st* config = _microHid->config;

	_buffer[0]  = MICROHID_DEVICE_DESCRIPTOR_SIZE;
	_buffer[1]  = MICROHID_DESCRIPTOR_TYPE_DEVICE;
	writeUint16(&_buffer[2], MICROHID_USB_VERSION_BCD);
	_buffer[4]  = 0;
	_buffer[5]  = 0;
	_buffer[6]  = 0;
	_buffer[7]  = MICROHID_ENDPOINT0_SIZE;
	writeUint16(&_buffer[8], config->vendorId);
	writeUint16(&_buffer[10], config->productId);
	writeUint16(&_buffer[12], config->deviceVersionBcd);
	_buffer[14] = (config->manufacturer != NULL) ? MICROHID_STRING_INDEX_MANUFACTURER : 0;
	_buffer[15] = (config->product != NULL) ? MICROHID_STRING_INDEX_PRODUCT : 0;
	_buffer[16] = (config->serialNumber != NULL) ? MICROHID_STRING_INDEX_SERIAL_NUMBER : 0;
	_buffer[17] = 1;

	return MICROHID_DEVICE_DESCRIPTOR_SIZE;
}

static void buildConfigurationDescriptor(MicroHID_st* _microHid){
	const MicroHID_Config_st* config     = _microHid->config;
	uint8_t*                  buffer     = _microHid->configurationDescriptor;
	uint16_t                  offset     = MICROHID_CONFIGURATION_HEADER_SIZE;
	uint8_t                   attributes = MICROHID_CONFIGURATION_ATTRIBUTES;

	if(config->selfPowered){
		attributes |= MICROHID_CONFIGURATION_SELF_POWERED;
	}
	if(config->remoteWakeup){
		attributes |= MICROHID_CONFIGURATION_REMOTE_WAKEUP;
	}

	for(uint8_t i = 0; i < config->interfaceCount; i++){
		const MicroHID_InterfaceConfig_st* interfaceConfig = &config->interfaces[i];
		bool                               hasOut          = (interfaceConfig->outEndpointSize != 0);

		buffer[offset + 0] = MICROHID_INTERFACE_DESCRIPTOR_SIZE;
		buffer[offset + 1] = MICROHID_DESCRIPTOR_TYPE_INTERFACE;
		buffer[offset + 2] = i;
		buffer[offset + 3] = 0;
		buffer[offset + 4] = hasOut ? 2 : 1;
		buffer[offset + 5] = MICROHID_CLASS_HID;
		buffer[offset + 6] = (interfaceConfig->protocol != MICROHID_PROTOCOL_NONE) ? MICROHID_SUBCLASS_BOOT : MICROHID_SUBCLASS_NONE;
		buffer[offset + 7] = (uint8_t)interfaceConfig->protocol;
		buffer[offset + 8] = 0;
		offset = (uint16_t)(offset + MICROHID_INTERFACE_DESCRIPTOR_SIZE);

		_microHid->interfaces[i].hidDescriptorOffset = offset;

		buffer[offset + 0] = MICROHID_HID_DESCRIPTOR_SIZE;
		buffer[offset + 1] = MICROHID_DESCRIPTOR_TYPE_HID;
		writeUint16(&buffer[offset + 2], MICROHID_HID_VERSION_BCD);
		buffer[offset + 4] = 0;
		buffer[offset + 5] = 1;
		buffer[offset + 6] = MICROHID_DESCRIPTOR_TYPE_REPORT;
		writeUint16(&buffer[offset + 7], interfaceConfig->reportDescriptorSize);
		offset = (uint16_t)(offset + MICROHID_HID_DESCRIPTOR_SIZE);

		offset = (uint16_t)(offset + buildEndpointDescriptor(&buffer[offset], getInEndpointAddress(i), interfaceConfig->inEndpointSize, interfaceConfig->pollingIntervalMs));
		if(hasOut){
			offset = (uint16_t)(offset + buildEndpointDescriptor(&buffer[offset], getOutEndpointAddress(i), interfaceConfig->outEndpointSize, interfaceConfig->pollingIntervalMs));
		}
	}

	buffer[0] = MICROHID_CONFIGURATION_HEADER_SIZE;
	buffer[1] = MICROHID_DESCRIPTOR_TYPE_CONFIGURATION;
	writeUint16(&buffer[2], offset);
	buffer[4] = config->interfaceCount;
	buffer[5] = MICROHID_CONFIGURATION_VALUE;
	buffer[6] = 0;
	buffer[7] = attributes;
	buffer[8] = (uint8_t)((config->maxPowerMa + 1) / 2);

	_microHid->configurationDescriptorSize = offset;
}

static uint16_t buildEndpointDescriptor(uint8_t* _buffer, uint8_t _endpointAddress, uint8_t _maxPacketSize, uint8_t _interval){
	_buffer[0] = MICROHID_ENDPOINT_DESCRIPTOR_SIZE;
	_buffer[1] = MICROHID_DESCRIPTOR_TYPE_ENDPOINT;
	_buffer[2] = _endpointAddress;
	_buffer[3] = MICROHID_ENDPOINT_TYPE_INTERRUPT;
	writeUint16(&_buffer[4], _maxPacketSize);
	_buffer[6] = _interval;

	return MICROHID_ENDPOINT_DESCRIPTOR_SIZE;
}

static uint16_t buildStringDescriptor(const char* _string, uint8_t* _buffer, uint16_t _bufferSize){
	uint16_t lengthMax = (uint16_t)((_bufferSize - 2) / 2);
	uint16_t length    = 0;

	if(lengthMax > MICROHID_STRING_LENGTH_MAX){
		lengthMax = MICROHID_STRING_LENGTH_MAX;
	}

	while((_string[length] != '\0') && (length < lengthMax)){
		_buffer[2 + (length * 2)] = (uint8_t)_string[length];
		_buffer[3 + (length * 2)] = 0;
		length++;
	}

	_buffer[0] = (uint8_t)(2 + (length * 2));
	_buffer[1] = MICROHID_DESCRIPTOR_TYPE_STRING;

	return _buffer[0];
}

static const char* getString(MicroHID_st* _microHid, uint8_t _index){
	const char* string = NULL;

	switch(_index){
	case MICROHID_STRING_INDEX_MANUFACTURER:{
		string = _microHid->config->manufacturer;
		break;
	}

	case MICROHID_STRING_INDEX_PRODUCT:{
		string = _microHid->config->product;
		break;
	}

	case MICROHID_STRING_INDEX_SERIAL_NUMBER:{
		string = _microHid->config->serialNumber;
		break;
	}

	default: break;
	}

	return string;
}

static MicroHID_Result_et validateConfig(const MicroHID_Config_st* _config, bool _remoteWakeupSupported){
	if((_config == NULL) || (_config->interfaces == NULL)){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	if((_config->interfaceCount == 0) || (_config->interfaceCount > MICROHID_INTERFACE_COUNT_MAX)){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	if((_config->maxPowerMa > MICROHID_MAX_POWER_MA) || (_config->remoteWakeup && !_remoteWakeupSupported)){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	for(uint8_t i = 0; i < _config->interfaceCount; i++){
		const MicroHID_InterfaceConfig_st* interfaceConfig = &_config->interfaces[i];

		if((interfaceConfig->reportDescriptor == NULL) || (interfaceConfig->reportDescriptorSize == 0)){
			return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
		}

		if((interfaceConfig->inEndpointSize == 0) || (interfaceConfig->inEndpointSize > MICROHID_ENDPOINT_SIZE_MAX)){
			return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
		}

		if((interfaceConfig->outEndpointSize > MICROHID_ENDPOINT_SIZE_MAX) || (interfaceConfig->pollingIntervalMs == 0)){
			return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
		}

		if(interfaceConfig->protocol > MICROHID_PROTOCOL_MOUSE){
			return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
		}
	}

	return MICROHID_RESULT_OK;
}
//-----Descriptors-----



//-----Helpers-----
static uint8_t getInterfaceByEndpoint(MicroHID_st* _microHid, uint8_t _endpointAddress){
	for(uint8_t i = 0; i < _microHid->config->interfaceCount; i++){
		if(_endpointAddress == getInEndpointAddress(i)){
			return i;
		}

		if((_microHid->config->interfaces[i].outEndpointSize != 0) && (_endpointAddress == getOutEndpointAddress(i))){
			return i;
		}
	}

	return MICROHID_INTERFACE_NONE;
}

static uint8_t getInEndpointAddress(uint8_t _interface){
	return (uint8_t)(MICROHID_ENDPOINT_DIRECTION_IN | (_interface + 1));
}

static uint8_t getOutEndpointAddress(uint8_t _interface){
	return (uint8_t)(_interface + 1);
}

static uint8_t selectReportId(MicroHID_st* _microHid, uint8_t _interface, uint8_t _reportId){
	if(MicroHID_GetProtocolMode(_microHid, _interface) == MICROHID_PROTOCOL_MODE_BOOT){
		return 0;
	}

	return _reportId;
}

static void pushHardwareEvent(MicroHID_st* _microHid, MicroHID_HardwareEvent_et _type, uint8_t _endpointNumber, const uint8_t* _setup){
	uint8_t head = _microHid->eventQueueHead;
	uint8_t next = (uint8_t)((head + 1) % MICROHID_EVENT_QUEUE_SIZE);

	if(next == _microHid->eventQueueTail){
		_microHid->eventDropCount = (uint8_t)(_microHid->eventDropCount + 1);
		return;
	}

	_microHid->eventQueue[head].type           = _type;
	_microHid->eventQueue[head].endpointNumber = _endpointNumber;
	if(_setup != NULL){
		for(uint8_t i = 0; i < MICROHID_SETUP_PACKET_SIZE; i++){
			_microHid->eventQueue[head].setup[i] = _setup[i];
		}
	}

	_microHid->eventQueueHead = next;
}

static void checkHardwareResult(MicroHID_st* _microHid, MicroHID_Result_et _result){
	if(_result != MICROHID_RESULT_OK){
		sendError(_microHid, MICROHID_RESULT_ERROR_HARDWARE);
	}
}

static void sendEvent(MicroHID_st* _microHid, MicroHID_Event_et _event, uint8_t _interface){
	if(_microHid->descriptor.eventCallback != NULL){
		_microHid->descriptor.eventCallback(_microHid, _event, _interface);
	}
}

static void sendError(MicroHID_st* _microHid, MicroHID_Result_et _result){
	if(_microHid->descriptor.errorCallback != NULL){
		_microHid->descriptor.errorCallback(_microHid, _result);
	}
}

static void writeUint16(uint8_t* _buffer, uint16_t _value){
	_buffer[0] = (uint8_t)(_value & 0xFF);
	_buffer[1] = (uint8_t)(_value >> 8);
}

static uint16_t readUint16(const uint8_t* _buffer){
	return (uint16_t)(_buffer[0] | (_buffer[1] << 8));
}

static uint16_t minUint16(uint16_t _a, uint16_t _b){
	return (_a < _b) ? _a : _b;
}
//-----Helpers-----

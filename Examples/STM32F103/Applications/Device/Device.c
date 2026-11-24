#include "Device.h"

//-----USB configuration-----
static const uint8_t keyboardReportDescriptor[] = {
	MICROHID_REPORT_DESCRIPTOR_KEYBOARD()
};

static const uint8_t mouseReportDescriptor[] = {
	MICROHID_REPORT_DESCRIPTOR_MOUSE()
};

static const MicroHID_InterfaceConfig_st usbHidInterfaces[DEVICE_USB_INTERFACE_COUNT] = {
	[DEVICE_USB_INTERFACE_KEYBOARD] = {
		.reportDescriptor     = keyboardReportDescriptor,
		.reportDescriptorSize = sizeof(keyboardReportDescriptor),
		.protocol             = MICROHID_PROTOCOL_KEYBOARD,
		.inEndpointSize       = 8,
		.outEndpointSize      = 0,
		.pollingIntervalMs    = 10,
	},
	[DEVICE_USB_INTERFACE_MOUSE] = {
		.reportDescriptor     = mouseReportDescriptor,
		.reportDescriptorSize = sizeof(mouseReportDescriptor),
		.protocol             = MICROHID_PROTOCOL_MOUSE,
		.inEndpointSize       = 8,
		.outEndpointSize      = 0,
		.pollingIntervalMs    = 10,
	},
};

static const MicroHID_Config_st usbHidConfig = {
	.vendorId         = 0x1209,
	.productId        = 0x0001,
	.deviceVersionBcd = 0x0100,
	.manufacturer     = "MicroHID",
	.product          = "MicroHID Keyboard and Mouse",
	.serialNumber     = "000001",
	.maxPowerMa       = 100,
	.selfPowered      = false,
	.remoteWakeup     = true,
	.interfaces       = usbHidInterfaces,
	.interfaceCount   = DEVICE_USB_INTERFACE_COUNT,
};
//-----USB configuration-----

static const char   typingText[] = "Hello from MicroHID!\n";

static const int8_t mouseDirections[4][2] = {
	{ DEVICE_MOUSE_STEP_SIZE,  0                      },
	{ 0,                       DEVICE_MOUSE_STEP_SIZE },
	{ -DEVICE_MOUSE_STEP_SIZE, 0                      },
	{ 0,                       -DEVICE_MOUSE_STEP_SIZE},
};

static void usbHidEvent(MicroHID_st* _microHid, MicroHID_Event_et _event, uint8_t _interface);
static void usbHidSetReport(MicroHID_st* _microHid, uint8_t _interface, MicroHID_ReportType_et _reportType, uint8_t _reportId, const uint8_t* _data, uint16_t _size);
static void usbHidError(MicroHID_st* _microHid, MicroHID_Result_et _result);
static void processTyping(Device_st* _device);
static void processMouse(Device_st* _device);
static bool getKeycode(char _symbol, uint8_t* _keycode, uint8_t* _modifier);

void Device_Init(Device_st* _device, Device_Descriptor_st* _descriptor){
	_device->descriptor = *_descriptor;

	_device->textIndex     = 0;
	_device->keyPressed    = false;
	_device->mouseStep     = 0;
	_device->keyboardLeds  = 0;
	_device->usbErrorCount = 0;

	MicroHID_SetEventCallback(_device->descriptor.usbHid, usbHidEvent, _device);
	MicroHID_SetSetReportCallback(_device->descriptor.usbHid, usbHidSetReport, _device);
	MicroHID_SetErrorCallback(_device->descriptor.usbHid, usbHidError, _device);

	if(MicroHID_Start(_device->descriptor.usbHid, &usbHidConfig) != MICROHID_RESULT_OK){
		_device->state = DEVICE_STATE_ERROR;
		return;
	}

	_device->state = DEVICE_STATE_WAIT_CONFIGURED;
}

void Device_Run(Device_st* _device){
	MicroHID_Run(_device->descriptor.usbHid);

	switch(_device->state){
	case DEVICE_STATE_TYPING:{
		processTyping(_device);
		break;
	}

	case DEVICE_STATE_MOVING_MOUSE:{
		processMouse(_device);
		break;
	}

	default: break;
	}
}

static void usbHidEvent(MicroHID_st* _microHid, MicroHID_Event_et _event, uint8_t _interface){
	Device_st* device = (Device_st*)_microHid->descriptor.context;

	(void)_interface;

	switch(_event){
	case MICROHID_EVENT_CONFIGURED:{
		if(device->state == DEVICE_STATE_WAIT_CONFIGURED){
			device->textIndex  = 0;
			device->keyPressed = false;

			device->state = DEVICE_STATE_TYPING;
		}
		break;
	}

	case MICROHID_EVENT_UNCONFIGURED:{
		if((device->state == DEVICE_STATE_TYPING) || (device->state == DEVICE_STATE_MOVING_MOUSE)){
			device->state = DEVICE_STATE_WAIT_CONFIGURED;
		}
		break;
	}

	default: break;
	}
}

static void usbHidSetReport(MicroHID_st* _microHid, uint8_t _interface, MicroHID_ReportType_et _reportType, uint8_t _reportId, const uint8_t* _data, uint16_t _size){
	Device_st* device = (Device_st*)_microHid->descriptor.context;

	(void)_reportId;

	if((_interface == DEVICE_USB_INTERFACE_KEYBOARD) && (_reportType == MICROHID_REPORT_TYPE_OUTPUT) && (_size >= 1)){
		device->keyboardLeds = _data[0];
	}
}

static void usbHidError(MicroHID_st* _microHid, MicroHID_Result_et _result){
	Device_st* device = (Device_st*)_microHid->descriptor.context;

	(void)_result;

	device->usbErrorCount++;
}

static void processTyping(Device_st* _device){
	MicroHID_st* usbHid = _device->descriptor.usbHid;

	if(!MicroHID_IsReady(usbHid, DEVICE_USB_INTERFACE_KEYBOARD)){
		return;
	}

	if(_device->keyPressed){
		if(MicroHID_SendKeyboardReport(usbHid, DEVICE_USB_INTERFACE_KEYBOARD, 0, 0, NULL) == MICROHID_RESULT_OK){
			_device->keyPressed = false;
		}
		return;
	}

	char symbol = typingText[_device->textIndex];
	if(symbol == '\0'){
		_device->mouseStep = 0;

		_device->state = DEVICE_STATE_MOVING_MOUSE;
		return;
	}

	uint8_t keycode  = MICROHID_KEY_NONE;
	uint8_t modifier = 0;
	if(!getKeycode(symbol, &keycode, &modifier)){
		_device->textIndex++;
		return;
	}

	uint8_t keycodes[MICROHID_KEYBOARD_KEY_COUNT] = {keycode, 0, 0, 0, 0, 0};
	if(MicroHID_SendKeyboardReport(usbHid, DEVICE_USB_INTERFACE_KEYBOARD, 0, modifier, keycodes) == MICROHID_RESULT_OK){
		_device->textIndex++;
		_device->keyPressed = true;
	}
}

static void processMouse(Device_st* _device){
	MicroHID_st* usbHid = _device->descriptor.usbHid;

	if(!MicroHID_IsReady(usbHid, DEVICE_USB_INTERFACE_MOUSE)){
		return;
	}

	if(_device->mouseStep >= (DEVICE_MOUSE_SIDE_STEP_COUNT * 4)){
		_device->state = DEVICE_STATE_DONE;
		return;
	}

	uint8_t side = (uint8_t)(_device->mouseStep / DEVICE_MOUSE_SIDE_STEP_COUNT);
	if(MicroHID_SendMouseReport(usbHid, DEVICE_USB_INTERFACE_MOUSE, 0, 0, mouseDirections[side][0], mouseDirections[side][1], 0, 0) == MICROHID_RESULT_OK){
		_device->mouseStep++;
	}
}

static bool getKeycode(char _symbol, uint8_t* _keycode, uint8_t* _modifier){
	*_modifier = 0;

	if((_symbol >= 'a') && (_symbol <= 'z')){
		*_keycode = (uint8_t)(MICROHID_KEY_A + (_symbol - 'a'));
		return true;
	}

	if((_symbol >= 'A') && (_symbol <= 'Z')){
		*_keycode  = (uint8_t)(MICROHID_KEY_A + (_symbol - 'A'));
		*_modifier = MICROHID_KEY_MODIFIER_LEFT_SHIFT;
		return true;
	}

	if((_symbol >= '1') && (_symbol <= '9')){
		*_keycode = (uint8_t)(MICROHID_KEY_1 + (_symbol - '1'));
		return true;
	}

	switch(_symbol){
	case '0':{
		*_keycode = MICROHID_KEY_0;
		break;
	}

	case ' ':{
		*_keycode = MICROHID_KEY_SPACE;
		break;
	}

	case '\n':{
		*_keycode = MICROHID_KEY_ENTER;
		break;
	}

	case '!':{
		*_keycode  = MICROHID_KEY_1;
		*_modifier = MICROHID_KEY_MODIFIER_LEFT_SHIFT;
		break;
	}

	case '.':{
		*_keycode = MICROHID_KEY_PERIOD;
		break;
	}

	case ',':{
		*_keycode = MICROHID_KEY_COMMA;
		break;
	}

	case '-':{
		*_keycode = MICROHID_KEY_MINUS;
		break;
	}

	default:{
		return false;
	}
	}

	return true;
}

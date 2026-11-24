// Host-тест MicroHID: эмуляция USB-хоста и аппаратного слоя.
// Сборка и запуск: make -C Tests

#include <stdio.h>
#include <string.h>
#include "MicroHID.h"

#define TEST_ENDPOINT_COUNT 16
#define TEST_EVENT_COUNT    16

#define CHECK(_condition) \
	do{ \
		testCount++; \
		if(!(_condition)){ \
			failCount++; \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #_condition); \
		} \
	}while(0)

//-----Mock hardware-----
typedef struct{
	uint8_t  data[256];
	uint16_t size;
	bool     pending;
} MockTransmit_st;

static MockTransmit_st mockTransmit[TEST_ENDPOINT_COUNT];
static uint8_t*        mockReceiveBuffer[TEST_ENDPOINT_COUNT];
static uint16_t        mockReceiveSize[TEST_ENDPOINT_COUNT];
static bool            mockReceiveArmed[TEST_ENDPOINT_COUNT];
static uint16_t        mockReceivedSize[TEST_ENDPOINT_COUNT];
static bool            mockStall[TEST_ENDPOINT_COUNT * 2];
static bool            mockOpen[TEST_ENDPOINT_COUNT * 2];
static uint8_t         mockAddress;
static bool            mockConnected;
static bool            mockRemoteWakeup;
static uint32_t        mockTick;

static int             eventCount[TEST_EVENT_COUNT];
static MicroHID_Event_et lastEvent;
static uint8_t         lastEventInterface;
static int             errorCount;
static MicroHID_Result_et lastError;
static uint8_t         setReportData[256];
static uint16_t        setReportSize;
static uint8_t         setReportInterface;
static MicroHID_ReportType_et setReportType;
static uint8_t         setReportId;
static int             setReportCount;

static int             testCount;
static int             failCount;

static int endpointIndex(uint8_t _address){
	return (_address & 0x0F) + (((_address & 0x80) != 0) ? TEST_ENDPOINT_COUNT : 0);
}

static uint32_t mockGetTick(void){
	return mockTick;
}

static MicroHID_Result_et mockSetConnection(MicroHID_st* _microHid, bool _connected){
	(void)_microHid;
	mockConnected = _connected;
	return MICROHID_RESULT_OK;
}

static void mockSetAddress(MicroHID_st* _microHid, uint8_t _address){
	(void)_microHid;
	mockAddress = _address;
}

static MicroHID_Result_et mockOpenEndpoint(MicroHID_st* _microHid, uint8_t _address, MicroHID_EndpointType_et _type, uint16_t _size){
	(void)_microHid;
	(void)_type;
	(void)_size;
	mockOpen[endpointIndex(_address)] = true;
	return MICROHID_RESULT_OK;
}

static void mockCloseEndpoint(MicroHID_st* _microHid, uint8_t _address){
	(void)_microHid;
	mockOpen[endpointIndex(_address)] = false;
}

static MicroHID_Result_et mockTransmitData(MicroHID_st* _microHid, uint8_t _address, const uint8_t* _data, uint16_t _size){
	(void)_microHid;
	MockTransmit_st* transmit = &mockTransmit[_address & 0x0F];
	if(_size > 0){
		memcpy(transmit->data, _data, _size);
	}
	transmit->size    = _size;
	transmit->pending = true;
	mockStall[endpointIndex(_address)] = false;
	return MICROHID_RESULT_OK;
}

static MicroHID_Result_et mockReceive(MicroHID_st* _microHid, uint8_t _address, uint8_t* _buffer, uint16_t _size){
	(void)_microHid;
	mockReceiveBuffer[_address & 0x0F] = _buffer;
	mockReceiveSize[_address & 0x0F]   = _size;
	mockReceiveArmed[_address & 0x0F]  = true;
	return MICROHID_RESULT_OK;
}

static uint16_t mockGetReceivedSize(MicroHID_st* _microHid, uint8_t _address){
	(void)_microHid;
	return mockReceivedSize[_address & 0x0F];
}

static void mockSetStall(MicroHID_st* _microHid, uint8_t _address, bool _stall){
	(void)_microHid;
	mockStall[endpointIndex(_address)] = _stall;
}

static void mockSetRemoteWakeup(MicroHID_st* _microHid, bool _active){
	(void)_microHid;
	mockRemoteWakeup = _active;
}

static void testEvent(MicroHID_st* _microHid, MicroHID_Event_et _event, uint8_t _interface){
	(void)_microHid;
	eventCount[_event]++;
	lastEvent          = _event;
	lastEventInterface = _interface;
}

static uint16_t testGetReport(MicroHID_st* _microHid, uint8_t _interface, MicroHID_ReportType_et _reportType, uint8_t _reportId, uint8_t* _buffer, uint16_t _bufferSize){
	(void)_microHid;
	if((_interface != 1) || (_reportType != MICROHID_REPORT_TYPE_FEATURE) || (_bufferSize < 3)){
		return 0;
	}
	_buffer[0] = _reportId;
	_buffer[1] = 0xAA;
	_buffer[2] = 0x55;
	return 3;
}

static void testSetReport(MicroHID_st* _microHid, uint8_t _interface, MicroHID_ReportType_et _reportType, uint8_t _reportId, const uint8_t* _data, uint16_t _size){
	(void)_microHid;
	setReportInterface = _interface;
	setReportType      = _reportType;
	setReportId        = _reportId;
	setReportSize      = _size;
	memcpy(setReportData, _data, _size);
	setReportCount++;
}

static void testError(MicroHID_st* _microHid, MicroHID_Result_et _result){
	(void)_microHid;
	errorCount++;
	lastError = _result;
}
//-----Mock hardware-----



//-----Host-----
static void hostSetup(MicroHID_st* _hid, uint8_t _requestType, uint8_t _request, uint16_t _value, uint16_t _index, uint16_t _length){
	uint8_t setup[8] = {
		_requestType, _request,
		(uint8_t)(_value & 0xFF), (uint8_t)(_value >> 8),
		(uint8_t)(_index & 0xFF), (uint8_t)(_index >> 8),
		(uint8_t)(_length & 0xFF), (uint8_t)(_length >> 8),
	};

	mockStall[endpointIndex(0x00)] = false;
	mockStall[endpointIndex(0x80)] = false;
	mockTransmit[0].pending        = false;
	mockReceiveArmed[0]            = false;

	MicroHID_SetupFromISR(_hid, setup);
	MicroHID_Run(_hid);
}

static bool hostStalled(void){
	return mockStall[endpointIndex(0x80)] && mockStall[endpointIndex(0x00)];
}

// Возвращает число принятых байт, -1 при STALL, -2 при протокольной ошибке
static int hostControlIn(MicroHID_st* _hid, uint8_t _requestType, uint8_t _request, uint16_t _value, uint16_t _index, uint16_t _length, uint8_t* _out){
	int total = 0;

	hostSetup(_hid, _requestType, _request, _value, _index, _length);

	while(1){
		if(hostStalled()){
			return -1;
		}
		if(!mockTransmit[0].pending){
			return -2;
		}

		uint16_t size = mockTransmit[0].size;
		memcpy(&_out[total], mockTransmit[0].data, size);
		total += size;
		mockTransmit[0].pending = false;

		MicroHID_DataInFromISR(_hid, 0);
		MicroHID_Run(_hid);

		if((size < MICROHID_ENDPOINT0_SIZE) || (total >= _length)){
			break;
		}
	}

	if(!mockReceiveArmed[0] || (mockReceiveSize[0] != 0) || mockTransmit[0].pending){
		return -2;
	}
	mockReceiveArmed[0] = false;
	mockReceivedSize[0] = 0;
	MicroHID_DataOutFromISR(_hid, 0);
	MicroHID_Run(_hid);

	return total;
}

// Возвращает 0 при успехе, -1 при STALL, -2 при протокольной ошибке
static int hostControlOut(MicroHID_st* _hid, uint8_t _requestType, uint8_t _request, uint16_t _value, uint16_t _index, const uint8_t* _data, uint16_t _length){
	uint16_t sent = 0;

	hostSetup(_hid, _requestType, _request, _value, _index, _length);

	while(sent < _length){
		if(hostStalled()){
			return -1;
		}
		if(!mockReceiveArmed[0]){
			return -2;
		}

		uint16_t size = (uint16_t)(_length - sent);
		if(size > MICROHID_ENDPOINT0_SIZE){
			size = MICROHID_ENDPOINT0_SIZE;
		}
		if(size > mockReceiveSize[0]){
			return -2;
		}

		memcpy(mockReceiveBuffer[0], &_data[sent], size);
		sent = (uint16_t)(sent + size);
		mockReceiveArmed[0] = false;
		mockReceivedSize[0] = size;
		MicroHID_DataOutFromISR(_hid, 0);
		MicroHID_Run(_hid);
	}

	if(hostStalled()){
		return -1;
	}
	if(!mockTransmit[0].pending || (mockTransmit[0].size != 0)){
		return -2;
	}
	mockTransmit[0].pending = false;
	MicroHID_DataInFromISR(_hid, 0);
	MicroHID_Run(_hid);

	return 0;
}

static int hostControlNoData(MicroHID_st* _hid, uint8_t _requestType, uint8_t _request, uint16_t _value, uint16_t _index){
	return hostControlOut(_hid, _requestType, _request, _value, _index, NULL, 0);
}

static void hostReset(MicroHID_st* _hid){
	MicroHID_ResetFromISR(_hid);
	MicroHID_Run(_hid);
}
//-----Host-----



//-----Configuration-----
static const uint8_t keyboardReportDescriptor[] = {
	MICROHID_REPORT_DESCRIPTOR_KEYBOARD(MICROHID_TEMPLATE_REPORT_ID(1))
};

static const uint8_t genericReportDescriptor[] = {
	MICROHID_REPORT_DESCRIPTOR_GENERIC_INOUT(63, )
};

static const MicroHID_InterfaceConfig_st testInterfaces[2] = {
	{
		.reportDescriptor     = keyboardReportDescriptor,
		.reportDescriptorSize = sizeof(keyboardReportDescriptor),
		.protocol             = MICROHID_PROTOCOL_KEYBOARD,
		.inEndpointSize       = 16,
		.outEndpointSize      = 8,
		.pollingIntervalMs    = 1,
	},
	{
		.reportDescriptor     = genericReportDescriptor,
		.reportDescriptorSize = sizeof(genericReportDescriptor),
		.protocol             = MICROHID_PROTOCOL_NONE,
		.inEndpointSize       = 64,
		.outEndpointSize      = 64,
		.pollingIntervalMs    = 4,
	},
};

static const MicroHID_Config_st testConfig = {
	.vendorId         = 0x1209,
	.productId        = 0xBEEF,
	.deviceVersionBcd = 0x0102,
	.manufacturer     = "MicroHID",
	.product          = "Thirty one characters product!!",
	.serialNumber     = NULL,
	.maxPowerMa       = 100,
	.selfPowered      = false,
	.remoteWakeup     = true,
	.interfaces       = testInterfaces,
	.interfaceCount   = 2,
};
//-----Configuration-----

int main(void){
	MicroHID_st hid;
	uint8_t     buffer[512];
	int         size;

	mockTick = 0xFFFFFF00;

	MicroHID_Descriptor_st descriptor = {
		.getTick           = mockGetTick,
		.setConnection     = mockSetConnection,
		.setAddress        = mockSetAddress,
		.openEndpoint      = mockOpenEndpoint,
		.closeEndpoint     = mockCloseEndpoint,
		.transmit          = mockTransmitData,
		.receive           = mockReceive,
		.getReceivedSize   = mockGetReceivedSize,
		.setStall          = mockSetStall,
		.setRemoteWakeup   = mockSetRemoteWakeup,
		.eventCallback     = NULL,
		.getReportCallback = NULL,
		.setReportCallback = NULL,
		.errorCallback     = NULL,
		.context           = NULL,
	};
	MicroHID_Init(&hid, &descriptor);
	MicroHID_SetEventCallback(&hid, testEvent, NULL);
	MicroHID_SetGetReportCallback(&hid, testGetReport, NULL);
	MicroHID_SetSetReportCallback(&hid, testSetReport, NULL);
	MicroHID_SetErrorCallback(&hid, testError, NULL);

	//-----Start-----
	MicroHID_Config_st badConfig = testConfig;
	badConfig.interfaceCount = 3;
	CHECK(MicroHID_Start(&hid, &badConfig) == MICROHID_RESULT_ERROR_INVALID_ARGUMENT);
	CHECK(MicroHID_Start(&hid, NULL) == MICROHID_RESULT_ERROR_INVALID_ARGUMENT);
	CHECK(MicroHID_Start(&hid, &testConfig) == MICROHID_RESULT_OK);
	CHECK(mockConnected);
	CHECK(MicroHID_Start(&hid, &testConfig) == MICROHID_RESULT_BUSY);

	//-----Reset-----
	hostReset(&hid);
	CHECK(eventCount[MICROHID_EVENT_RESET] == 1);
	CHECK(mockOpen[endpointIndex(0x00)] && mockOpen[endpointIndex(0x80)]);

	//-----Device descriptor-----
	size = hostControlIn(&hid, 0x80, 0x06, 0x0100, 0, 64, buffer);
	CHECK(size == 18);
	CHECK((buffer[0] == 18) && (buffer[1] == 1));
	CHECK((buffer[7] == MICROHID_ENDPOINT0_SIZE));
	CHECK((buffer[8] == 0x09) && (buffer[9] == 0x12) && (buffer[10] == 0xEF) && (buffer[11] == 0xBE));
	CHECK((buffer[14] == 1) && (buffer[15] == 2) && (buffer[16] == 0));

	size = hostControlIn(&hid, 0x80, 0x06, 0x0100, 0, 8, buffer);
	CHECK(size == 8);

	//-----Set address-----
	CHECK(hostControlNoData(&hid, 0x00, 0x05, 5, 0) == 0);
	CHECK(mockAddress == 5);

	//-----Configuration descriptor-----
	size = hostControlIn(&hid, 0x80, 0x06, 0x0200, 0, 9, buffer);
	CHECK(size == 9);
	CHECK((buffer[2] | (buffer[3] << 8)) == 73);
	CHECK(buffer[4] == 2);
	CHECK(buffer[7] == (0x80 | 0x20));
	CHECK(buffer[8] == 50);

	size = hostControlIn(&hid, 0x80, 0x06, 0x0200, 0, 255, buffer);
	CHECK(size == 73);
	CHECK((buffer[9 + 5] == 3) && (buffer[9 + 6] == 1) && (buffer[9 + 7] == 1));
	CHECK((buffer[18 + 1] == 0x21) && (buffer[18 + 7] == sizeof(keyboardReportDescriptor)));
	CHECK((buffer[27 + 2] == 0x81) && (buffer[27 + 4] == 16) && (buffer[27 + 6] == 1));
	CHECK((buffer[34 + 2] == 0x01) && (buffer[34 + 4] == 8));
	CHECK((buffer[41 + 2] == 1) && (buffer[41 + 6] == 0) && (buffer[41 + 7] == 0));
	CHECK((buffer[59 + 2] == 0x82) && (buffer[66 + 2] == 0x02));

	//-----Strings-----
	size = hostControlIn(&hid, 0x80, 0x06, 0x0300, 0, 255, buffer);
	CHECK((size == 4) && (buffer[2] == 0x09) && (buffer[3] == 0x04));

	size = hostControlIn(&hid, 0x80, 0x06, 0x0302, 0x0409, 255, buffer);
	CHECK(size == 64);
	CHECK((buffer[0] == 64) && (buffer[1] == 3) && (buffer[2] == 'T') && (buffer[3] == 0) && (buffer[62] == '!'));

	size = hostControlIn(&hid, 0x80, 0x06, 0x0303, 0x0409, 255, buffer);
	CHECK(size == -1);

	size = hostControlIn(&hid, 0x80, 0x06, 0x0600, 0, 10, buffer);
	CHECK(size == -1);

	//-----Unknown request-----
	CHECK(hostControlNoData(&hid, 0x40, 0x77, 0, 0) == -1);

	//-----Set configuration-----
	CHECK(!MicroHID_IsConfigured(&hid));
	CHECK(hostControlNoData(&hid, 0x00, 0x09, 2, 0) == -1);
	CHECK(hostControlNoData(&hid, 0x00, 0x09, 1, 0) == 0);
	CHECK(MicroHID_IsConfigured(&hid));
	CHECK(eventCount[MICROHID_EVENT_CONFIGURED] == 1);
	CHECK(mockOpen[endpointIndex(0x81)] && mockOpen[endpointIndex(0x01)]);
	CHECK(mockOpen[endpointIndex(0x82)] && mockOpen[endpointIndex(0x02)]);
	CHECK(mockReceiveArmed[1] && (mockReceiveSize[1] == 8));
	CHECK(mockReceiveArmed[2] && (mockReceiveSize[2] == 64));

	size = hostControlIn(&hid, 0x80, 0x08, 0, 0, 1, buffer);
	CHECK((size == 1) && (buffer[0] == 1));

	//-----Report descriptor-----
	size = hostControlIn(&hid, 0x81, 0x06, 0x2200, 0, 255, buffer);
	CHECK(size == (int)sizeof(keyboardReportDescriptor));
	CHECK(memcmp(buffer, keyboardReportDescriptor, sizeof(keyboardReportDescriptor)) == 0);

	size = hostControlIn(&hid, 0x81, 0x06, 0x2100, 1, 255, buffer);
	CHECK((size == 9) && (buffer[1] == 0x21) && (buffer[7] == sizeof(genericReportDescriptor)));

	size = hostControlIn(&hid, 0x81, 0x06, 0x2200, 5, 255, buffer);
	CHECK(size == -1);

	//-----Idle and protocol-----
	CHECK(hostControlNoData(&hid, 0x21, 0x0A, 0x7D00, 0) == 0);
	CHECK(MicroHID_GetIdleRate(&hid, 0) == 0x7D);
	size = hostControlIn(&hid, 0xA1, 0x02, 0, 0, 1, buffer);
	CHECK((size == 1) && (buffer[0] == 0x7D));

	CHECK(hostControlNoData(&hid, 0x21, 0x0B, 0, 0) == 0);
	CHECK(eventCount[MICROHID_EVENT_PROTOCOL_CHANGED] == 1);
	CHECK(lastEventInterface == 0);
	CHECK(MicroHID_GetProtocolMode(&hid, 0) == MICROHID_PROTOCOL_MODE_BOOT);
	size = hostControlIn(&hid, 0xA1, 0x03, 0, 0, 1, buffer);
	CHECK((size == 1) && (buffer[0] == 0));

	//-----Keyboard report in boot mode-----
	uint8_t keycodes[MICROHID_KEYBOARD_KEY_COUNT] = {MICROHID_KEY_A, 0, 0, 0, 0, 0};
	CHECK(MicroHID_IsReady(&hid, 0));
	CHECK(MicroHID_SendKeyboardReport(&hid, 0, 1, MICROHID_KEY_MODIFIER_LEFT_SHIFT, keycodes) == MICROHID_RESULT_OK);
	CHECK(mockTransmit[1].pending && (mockTransmit[1].size == 8));
	CHECK((mockTransmit[1].data[0] == MICROHID_KEY_MODIFIER_LEFT_SHIFT) && (mockTransmit[1].data[2] == MICROHID_KEY_A));
	CHECK(!MicroHID_IsReady(&hid, 0));
	CHECK(MicroHID_SendKeyboardReport(&hid, 0, 1, 0, NULL) == MICROHID_RESULT_BUSY);
	mockTransmit[1].pending = false;
	MicroHID_DataInFromISR(&hid, 1);
	MicroHID_Run(&hid);
	CHECK(eventCount[MICROHID_EVENT_REPORT_SENT] == 1);
	CHECK(MicroHID_IsReady(&hid, 0));

	//-----Keyboard report in report mode-----
	CHECK(hostControlNoData(&hid, 0x21, 0x0B, 1, 0) == 0);
	CHECK(MicroHID_SendKeyboardReport(&hid, 0, 1, 0, NULL) == MICROHID_RESULT_OK);
	CHECK((mockTransmit[1].size == 9) && (mockTransmit[1].data[0] == 1));
	MicroHID_DataInFromISR(&hid, 1);
	MicroHID_Run(&hid);

	//-----Report size validation-----
	CHECK(MicroHID_SendReport(&hid, 1, 1, buffer, 64) == MICROHID_RESULT_ERROR_INVALID_ARGUMENT);
	CHECK(MicroHID_SendReport(&hid, 2, 0, buffer, 1) == MICROHID_RESULT_ERROR_INVALID_ARGUMENT);
	CHECK(MicroHID_SendReport(&hid, 1, 0, buffer, 64) == MICROHID_RESULT_OK);
	MicroHID_DataInFromISR(&hid, 2);
	MicroHID_Run(&hid);

	//-----Set report via control, multi packet-----
	uint8_t outputReport[100];
	for(int i = 0; i < 100; i++){
		outputReport[i] = (uint8_t)i;
	}
	CHECK(hostControlOut(&hid, 0x21, 0x09, 0x0305, 1, outputReport, 100) == 0);
	CHECK((setReportCount == 1) && (setReportSize == 100) && (setReportInterface == 1));
	CHECK((setReportType == MICROHID_REPORT_TYPE_FEATURE) && (setReportId == 5));
	CHECK(memcmp(setReportData, outputReport, 100) == 0);

	CHECK(hostControlOut(&hid, 0x21, 0x09, 0x0200, 0, outputReport, 200) == -1);

	//-----Get report-----
	size = hostControlIn(&hid, 0xA1, 0x01, 0x0307, 1, 64, buffer);
	CHECK((size == 3) && (buffer[0] == 7) && (buffer[1] == 0xAA));
	size = hostControlIn(&hid, 0xA1, 0x01, 0x0100, 0, 64, buffer);
	CHECK(size == -1);

	//-----Interrupt OUT-----
	mockReceiveArmed[2] = false;
	memcpy(mockReceiveBuffer[2], "\x11\x22\x33", 3);
	mockReceivedSize[2] = 3;
	MicroHID_DataOutFromISR(&hid, 2);
	MicroHID_Run(&hid);
	CHECK((setReportCount == 2) && (setReportInterface == 1) && (setReportType == MICROHID_REPORT_TYPE_OUTPUT));
	CHECK((setReportSize == 3) && (setReportData[2] == 0x33));
	CHECK(mockReceiveArmed[2]);

	//-----Endpoint halt-----
	CHECK(hostControlNoData(&hid, 0x02, 0x03, 0, 0x81) == 0);
	CHECK(mockStall[endpointIndex(0x81)]);
	size = hostControlIn(&hid, 0x82, 0x00, 0, 0x81, 2, buffer);
	CHECK((size == 2) && (buffer[0] == 1));
	CHECK(MicroHID_SendKeyboardReport(&hid, 0, 0, 0, NULL) == MICROHID_RESULT_BUSY);
	CHECK(hostControlNoData(&hid, 0x02, 0x01, 0, 0x81) == 0);
	CHECK(!mockStall[endpointIndex(0x81)]);
	CHECK(MicroHID_IsReady(&hid, 0));
	CHECK(hostControlNoData(&hid, 0x02, 0x03, 0, 0x85) == -1);

	//-----Remote wakeup-----
	CHECK(MicroHID_RemoteWakeup(&hid) == MICROHID_RESULT_ERROR_NOT_READY);
	CHECK(hostControlNoData(&hid, 0x00, 0x03, 1, 0) == 0);
	size = hostControlIn(&hid, 0x80, 0x00, 0, 0, 2, buffer);
	CHECK((size == 2) && (buffer[0] == 0x02));

	MicroHID_SuspendFromISR(&hid);
	MicroHID_Run(&hid);
	CHECK(MicroHID_IsSuspended(&hid));
	CHECK(eventCount[MICROHID_EVENT_SUSPEND] == 1);
	CHECK(MicroHID_SendKeyboardReport(&hid, 0, 0, 0, NULL) == MICROHID_RESULT_ERROR_NOT_READY);

	mockTick = 0xFFFFFFFA;
	CHECK(MicroHID_RemoteWakeup(&hid) == MICROHID_RESULT_OK);
	CHECK(mockRemoteWakeup);
	CHECK(MicroHID_RemoteWakeup(&hid) == MICROHID_RESULT_BUSY);
	mockTick = 0x00000003;
	MicroHID_Run(&hid);
	CHECK(mockRemoteWakeup);
	mockTick = 0x00000004;
	MicroHID_Run(&hid);
	CHECK(!mockRemoteWakeup);

	MicroHID_ResumeFromISR(&hid);
	MicroHID_Run(&hid);
	CHECK(!MicroHID_IsSuspended(&hid));
	CHECK(eventCount[MICROHID_EVENT_RESUME] == 1);

	//-----Event queue overflow-----
	for(int i = 0; i < MICROHID_EVENT_QUEUE_SIZE + 4; i++){
		MicroHID_ResumeFromISR(&hid);
	}
	MicroHID_Run(&hid);
	CHECK((errorCount == 1) && (lastError == MICROHID_RESULT_ERROR_OVERFLOW));
	MicroHID_Run(&hid);
	CHECK(errorCount == 1);

	//-----Bus reset while configured-----
	hostReset(&hid);
	CHECK(!MicroHID_IsConfigured(&hid));
	CHECK(eventCount[MICROHID_EVENT_UNCONFIGURED] == 1);
	CHECK(eventCount[MICROHID_EVENT_RESET] == 2);
	CHECK(!mockOpen[endpointIndex(0x81)] && !mockOpen[endpointIndex(0x02)]);
	CHECK(MicroHID_GetIdleRate(&hid, 0) == 0);

	//-----Stop-----
	MicroHID_Stop(&hid);
	CHECK(!mockConnected);
	CHECK(MicroHID_SendReport(&hid, 0, 0, buffer, 1) == MICROHID_RESULT_ERROR_INVALID_ARGUMENT);
	CHECK(MicroHID_Start(&hid, &testConfig) == MICROHID_RESULT_OK);

	printf("%d checks, %d failed\n", testCount, failCount);

	return (failCount == 0) ? 0 : 1;
}

#include "Board.h"
#include "main.h"
#include "usb.h"

// Раскладка PMA STM32F103 (512 байт): таблица BTABLE на 8 конечных точек,
// далее по 64 байта на каждое направление каждой конечной точки
#define BOARD_USB_PMA_SIZE            512
#define BOARD_USB_PMA_BTABLE_SIZE     64
#define BOARD_USB_PMA_ENDPOINT_SIZE   64
#define BOARD_USB_ENDPOINT_NUMBER     0x0F
#define BOARD_USB_ENDPOINT_IN         0x80

static Board_st* boardInstance = NULL;

static uint32_t           getTick(void);
static PCD_HandleTypeDef* getUsbHandle(MicroHID_st* _microHid);
static MicroHID_Result_et usbSetConnection(MicroHID_st* _microHid, bool _connected);
static void               usbSetAddress(MicroHID_st* _microHid, uint8_t _address);
static MicroHID_Result_et usbOpenEndpoint(MicroHID_st* _microHid, uint8_t _endpointAddress, MicroHID_EndpointType_et _type, uint16_t _maxPacketSize);
static void               usbCloseEndpoint(MicroHID_st* _microHid, uint8_t _endpointAddress);
static MicroHID_Result_et usbTransmit(MicroHID_st* _microHid, uint8_t _endpointAddress, const uint8_t* _data, uint16_t _size);
static MicroHID_Result_et usbReceive(MicroHID_st* _microHid, uint8_t _endpointAddress, uint8_t* _buffer, uint16_t _size);
static uint16_t           usbGetReceivedSize(MicroHID_st* _microHid, uint8_t _endpointAddress);
static void               usbSetStall(MicroHID_st* _microHid, uint8_t _endpointAddress, bool _stall);
static void               usbSetRemoteWakeup(MicroHID_st* _microHid, bool _active);
static MicroHID_Result_et convertResult(HAL_StatusTypeDef _status);

void Board_Init(Board_st* _board){
	boardInstance = _board;

	MicroHID_Descriptor_st usbHidDescriptor = {
		.getTick           = getTick,
		.setConnection     = usbSetConnection,
		.setAddress        = usbSetAddress,
		.openEndpoint      = usbOpenEndpoint,
		.closeEndpoint     = usbCloseEndpoint,
		.transmit          = usbTransmit,
		.receive           = usbReceive,
		.getReceivedSize   = usbGetReceivedSize,
		.setStall          = usbSetStall,
		.setRemoteWakeup   = usbSetRemoteWakeup,
		.eventCallback     = NULL,
		.getReportCallback = NULL,
		.setReportCallback = NULL,
		.errorCallback     = NULL,
		.context           = NULL,
	};
	MicroHID_Init(&_board->usbHid, &usbHidDescriptor);
}

//-----HAL callbacks-----
void HAL_PCD_ResetCallback(PCD_HandleTypeDef* hpcd){
	if((boardInstance != NULL) && (hpcd == &hpcd_USB_FS)){
		MicroHID_ResetFromISR(&boardInstance->usbHid);
	}
}

void HAL_PCD_SetupStageCallback(PCD_HandleTypeDef* hpcd){
	if((boardInstance != NULL) && (hpcd == &hpcd_USB_FS)){
		MicroHID_SetupFromISR(&boardInstance->usbHid, (const uint8_t*)hpcd->Setup);
	}
}

void HAL_PCD_DataInStageCallback(PCD_HandleTypeDef* hpcd, uint8_t epnum){
	if((boardInstance != NULL) && (hpcd == &hpcd_USB_FS)){
		MicroHID_DataInFromISR(&boardInstance->usbHid, epnum);
	}
}

void HAL_PCD_DataOutStageCallback(PCD_HandleTypeDef* hpcd, uint8_t epnum){
	if((boardInstance != NULL) && (hpcd == &hpcd_USB_FS)){
		MicroHID_DataOutFromISR(&boardInstance->usbHid, epnum);
	}
}

void HAL_PCD_SuspendCallback(PCD_HandleTypeDef* hpcd){
	if((boardInstance != NULL) && (hpcd == &hpcd_USB_FS)){
		MicroHID_SuspendFromISR(&boardInstance->usbHid);
	}
}

void HAL_PCD_ResumeCallback(PCD_HandleTypeDef* hpcd){
	if((boardInstance != NULL) && (hpcd == &hpcd_USB_FS)){
		MicroHID_ResumeFromISR(&boardInstance->usbHid);
	}
}
//-----HAL callbacks-----

static uint32_t getTick(void){
	return HAL_GetTick();
}

static PCD_HandleTypeDef* getUsbHandle(MicroHID_st* _microHid){
	if(_microHid == &boardInstance->usbHid){
		return &hpcd_USB_FS;
	}

	return NULL;
}

static MicroHID_Result_et usbSetConnection(MicroHID_st* _microHid, bool _connected){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd == NULL){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	if(_connected){
		return convertResult(HAL_PCD_Start(pcd));
	}

	return convertResult(HAL_PCD_Stop(pcd));
}

static void usbSetAddress(MicroHID_st* _microHid, uint8_t _address){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd != NULL){
		(void)HAL_PCD_SetAddress(pcd, _address);
	}
}

static MicroHID_Result_et usbOpenEndpoint(MicroHID_st* _microHid, uint8_t _endpointAddress, MicroHID_EndpointType_et _type, uint16_t _maxPacketSize){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if((pcd == NULL) || (_maxPacketSize > BOARD_USB_PMA_ENDPOINT_SIZE)){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	uint8_t  endpointIndex = (uint8_t)(((_endpointAddress & BOARD_USB_ENDPOINT_NUMBER) * 2) + (((_endpointAddress & BOARD_USB_ENDPOINT_IN) != 0) ? 1 : 0));
	uint16_t pmaAddress    = (uint16_t)(BOARD_USB_PMA_BTABLE_SIZE + (endpointIndex * BOARD_USB_PMA_ENDPOINT_SIZE));

	if((pmaAddress + BOARD_USB_PMA_ENDPOINT_SIZE) > BOARD_USB_PMA_SIZE){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	if(HAL_PCDEx_PMAConfig(pcd, _endpointAddress, PCD_SNG_BUF, pmaAddress) != HAL_OK){
		return MICROHID_RESULT_ERROR_HARDWARE;
	}

	uint8_t halType = (_type == MICROHID_ENDPOINT_TYPE_CONTROL) ? EP_TYPE_CTRL : EP_TYPE_INTR;

	return convertResult(HAL_PCD_EP_Open(pcd, _endpointAddress, _maxPacketSize, halType));
}

static void usbCloseEndpoint(MicroHID_st* _microHid, uint8_t _endpointAddress){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd != NULL){
		(void)HAL_PCD_EP_Close(pcd, _endpointAddress);
	}
}

static MicroHID_Result_et usbTransmit(MicroHID_st* _microHid, uint8_t _endpointAddress, const uint8_t* _data, uint16_t _size){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd == NULL){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	return convertResult(HAL_PCD_EP_Transmit(pcd, _endpointAddress, (uint8_t*)_data, _size));
}

static MicroHID_Result_et usbReceive(MicroHID_st* _microHid, uint8_t _endpointAddress, uint8_t* _buffer, uint16_t _size){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd == NULL){
		return MICROHID_RESULT_ERROR_INVALID_ARGUMENT;
	}

	return convertResult(HAL_PCD_EP_Receive(pcd, _endpointAddress, _buffer, _size));
}

static uint16_t usbGetReceivedSize(MicroHID_st* _microHid, uint8_t _endpointAddress){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd == NULL){
		return 0;
	}

	return (uint16_t)HAL_PCD_EP_GetRxCount(pcd, _endpointAddress);
}

static void usbSetStall(MicroHID_st* _microHid, uint8_t _endpointAddress, bool _stall){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd == NULL){
		return;
	}

	if(_stall){
		(void)HAL_PCD_EP_SetStall(pcd, _endpointAddress);
	}
	else{
		(void)HAL_PCD_EP_ClrStall(pcd, _endpointAddress);
	}
}

static void usbSetRemoteWakeup(MicroHID_st* _microHid, bool _active){
	PCD_HandleTypeDef* pcd = getUsbHandle(_microHid);

	if(pcd == NULL){
		return;
	}

	if(_active){
		(void)HAL_PCD_ActivateRemoteWakeup(pcd);
	}
	else{
		(void)HAL_PCD_DeActivateRemoteWakeup(pcd);
	}
}

static MicroHID_Result_et convertResult(HAL_StatusTypeDef _status){
	switch(_status){
	case HAL_OK:{
		return MICROHID_RESULT_OK;
	}

	case HAL_BUSY:{
		return MICROHID_RESULT_BUSY;
	}

	default: break;
	}

	return MICROHID_RESULT_ERROR_HARDWARE;
}

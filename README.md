# MicroHID

Минималистичный USB Device стек только для класса HID. Аналог TinyUSB, сведённый к одной задаче: перечисление устройства и обмен HID-отчётами.

- Аппаратно-независимая библиотека: вся работа с USB-периферией идёт через функции из дескриптора, их реализация находится в `Board.c`.
- ISR только регистрирует событие (`…FromISR` кладёт его в кольцевую очередь), вся обработка выполняется в неблокирующем `MicroHID_Run`.
- Дескрипторы устройства и конфигурации строятся автоматически из `MicroHID_Config_st`, их не нужно писать байтами.
- Несколько HID-интерфейсов (по умолчанию до 2), у каждого IN и необязательная OUT конечная точка.
- Boot-протокол клавиатуры и мыши, `GET/SET_REPORT`, `GET/SET_IDLE`, `GET/SET_PROTOCOL`, `ENDPOINT_HALT`, suspend/resume, remote wakeup.
- Нет глобальных переменных и динамической памяти, всё состояние хранится в `MicroHID_st` (≈ 750 байт RAM при настройках по умолчанию).
- Заголовки компилируются в C++.

## Состав

```
MicroHID.h          ← объект, дескриптор, API
MicroHID.c          ← ядро: control-передачи, стандартные и HID-запросы
MicroHIDReport.h    ← макросы report-дескрипторов, шаблоны, коды клавиш
Examples/STM32F103/ ← Board (HAL PCD), приложение Device, фрагмент main.c
Tests/              ← host-тест с эмуляцией USB-хоста (make -C Tests)
```

## Аппаратные функции (дескриптор)

| Поле | Назначение |
|---|---|
| `getTick` | миллисекундный тик |
| `setConnection` | подключить/отключить устройство от шины (pull-up, запуск контроллера) |
| `setAddress` | установить адрес. Вызывается **до** статусной стадии SET_ADDRESS; если контроллер требует применять адрес после неё (STM32 USB FS), это делает порт (HAL делает это сам) |
| `openEndpoint` / `closeEndpoint` | открыть/закрыть конечную точку |
| `transmit` | начать IN-передачу (≤ max packet size). Буфер остаётся валидным до завершения |
| `receive` | подготовить приём OUT-пакета в буфер |
| `getReceivedSize` | размер последнего принятого OUT-пакета |
| `setStall` | установить/снять STALL |
| `setRemoteWakeup` | сигнал RESUME. Необязательно: `NULL`, если remote wakeup не нужен |

События от контроллера (вызываются из ISR/колбэков HAL в `Board.c`):
`MicroHID_ResetFromISR`, `MicroHID_SetupFromISR`, `MicroHID_DataInFromISR`, `MicroHID_DataOutFromISR`, `MicroHID_SuspendFromISR`, `MicroHID_ResumeFromISR`.

## Жизненный цикл

1. `Board_Init` вызывает `MicroHID_Init` с аппаратными функциями; колбэки = `NULL`.
2. Приложение в своём `_Init` подписывается (`MicroHID_Set…Callback`) и вызывает `MicroHID_Start(&usbHid, &config)`. Конфигурация — `static const` таблица приложения, она должна жить всё время работы.
3. `Device_Run` вызывает `MicroHID_Run`. Вызывать как можно чаще (≤ 1 мс): после сброса шины хост ждёт ответа на SETUP.

```c
static const uint8_t keyboardReportDescriptor[] = {
	MICROHID_REPORT_DESCRIPTOR_KEYBOARD()
};

static const MicroHID_InterfaceConfig_st usbHidInterfaces[1] = {
	{
		.reportDescriptor     = keyboardReportDescriptor,
		.reportDescriptorSize = sizeof(keyboardReportDescriptor),
		.protocol             = MICROHID_PROTOCOL_KEYBOARD,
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
	.product          = "Keyboard",
	.serialNumber     = NULL,
	.maxPowerMa       = 100,
	.selfPowered      = false,
	.remoteWakeup     = false,
	.interfaces       = usbHidInterfaces,
	.interfaceCount   = 1,
};
```

Отправка отчёта:

```c
if(MicroHID_IsReady(usbHid, 0)){
	uint8_t keycodes[MICROHID_KEYBOARD_KEY_COUNT] = {MICROHID_KEY_A, 0, 0, 0, 0, 0};
	MicroHID_Result_et result = MicroHID_SendKeyboardReport(usbHid, 0, 0, 0, keycodes);
	...
}
```

`MicroHID_SendReport` возвращает `BUSY`, пока предыдущий отчёт интерфейса не забрал хост; завершение приходит событием `MICROHID_EVENT_REPORT_SENT`. Помощники `SendKeyboardReport`/`SendMouseReport` в boot-режиме сами отбрасывают Report ID.

## Колбэки

| Колбэк | Когда |
|---|---|
| `eventCallback` | `RESET`, `CONFIGURED`, `UNCONFIGURED`, `SUSPEND`, `RESUME`, `REPORT_SENT` (интерфейс), `PROTOCOL_CHANGED` (интерфейс) |
| `getReportCallback` | `GET_REPORT` по EP0. Возвращает размер, `0` = STALL |
| `setReportCallback` | `SET_REPORT` по EP0 (данные с Report ID, если он используется) или OUT-отчёт с interrupt OUT (`reportId = 0`, данные как приняты) |
| `errorCallback` | `ERROR_HARDWARE` (отказ аппаратной функции), `ERROR_OVERFLOW` (переполнение очереди событий ISR) |

## Настройки (`#define` до подключения или `-D`)

| Макрос | По умолчанию |
|---|---|
| `MICROHID_INTERFACE_COUNT_MAX` | 2 |
| `MICROHID_ENDPOINT0_SIZE` | 64 |
| `MICROHID_ENDPOINT_SIZE_MAX` | 64 |
| `MICROHID_CONTROL_BUFFER_SIZE` | 128 (максимальный SET/GET_REPORT по EP0 и длина строк) |
| `MICROHID_EVENT_QUEUE_SIZE` | 16 |

Интерфейс `i` использует конечные точки `0x81 + i` (IN) и `0x01 + i` (OUT).

## Порт STM32F103 (HAL PCD)

См. `Examples/STM32F103`. В CubeMX включить USB Device FS **без** Middleware USB_DEVICE и прерывание USB. `Board.c` реализует аппаратные функции поверх `HAL_PCD_*` и переопределяет weak-колбэки `HAL_PCD_*Callback`. PMA распределяется статически по 64 байта на направление: на F103 (512 байт PMA) помещаются EP0 + 2 интерфейса с IN и OUT по 64 байта.

На Blue Pill резистор подтяжки D+ впаян, программного отключения нет: для переподключения после прошивки передёрните кабель или реализуйте `HAL_PCDEx_SetConnectionState` в `Board.c`, если на плате есть ключ.

Под другие контроллеры (STM32 OTG, GD32, CH32, nRF и т.д.) переписывается только `Board.c`.

## Не реализовано

- Автоповтор отчётов по `SET_IDLE`: значение хранится и отдаётся по `GET_IDLE`, повтор при необходимости делает приложение.
- High-Speed, композитные устройства с не-HID классами, альтернативные настройки интерфейсов.

#ifndef MICROHIDREPORT_H_
#define MICROHIDREPORT_H_

#include <stdint.h>

//-----Helpers-----
#define MICROHID_LOW_BYTE(_value)                       ((uint8_t)((_value) & 0xFF))
#define MICROHID_HIGH_BYTE(_value)                      ((uint8_t)(((_value) >> 8) & 0xFF))
//-----Helpers-----



//-----Items-----
#define MICROHID_USAGE_PAGE(_page)                      0x05, MICROHID_LOW_BYTE(_page)
#define MICROHID_USAGE_PAGE_16(_page)                   0x06, MICROHID_LOW_BYTE(_page), MICROHID_HIGH_BYTE(_page)
#define MICROHID_USAGE(_usage)                          0x09, MICROHID_LOW_BYTE(_usage)
#define MICROHID_USAGE_16(_usage)                       0x0A, MICROHID_LOW_BYTE(_usage), MICROHID_HIGH_BYTE(_usage)
#define MICROHID_USAGE_MIN(_usage)                      0x19, MICROHID_LOW_BYTE(_usage)
#define MICROHID_USAGE_MIN_16(_usage)                   0x1A, MICROHID_LOW_BYTE(_usage), MICROHID_HIGH_BYTE(_usage)
#define MICROHID_USAGE_MAX(_usage)                      0x29, MICROHID_LOW_BYTE(_usage)
#define MICROHID_USAGE_MAX_16(_usage)                   0x2A, MICROHID_LOW_BYTE(_usage), MICROHID_HIGH_BYTE(_usage)
#define MICROHID_LOGICAL_MIN(_value)                    0x15, MICROHID_LOW_BYTE(_value)
#define MICROHID_LOGICAL_MIN_16(_value)                 0x16, MICROHID_LOW_BYTE(_value), MICROHID_HIGH_BYTE(_value)
#define MICROHID_LOGICAL_MAX(_value)                    0x25, MICROHID_LOW_BYTE(_value)
#define MICROHID_LOGICAL_MAX_16(_value)                 0x26, MICROHID_LOW_BYTE(_value), MICROHID_HIGH_BYTE(_value)
#define MICROHID_REPORT_SIZE(_bits)                     0x75, MICROHID_LOW_BYTE(_bits)
#define MICROHID_REPORT_COUNT(_count)                   0x95, MICROHID_LOW_BYTE(_count)
#define MICROHID_REPORT_ID(_id)                         0x85, MICROHID_LOW_BYTE(_id)
#define MICROHID_INPUT(_flags)                          0x81, MICROHID_LOW_BYTE(_flags)
#define MICROHID_OUTPUT(_flags)                         0x91, MICROHID_LOW_BYTE(_flags)
#define MICROHID_FEATURE(_flags)                        0xB1, MICROHID_LOW_BYTE(_flags)
#define MICROHID_COLLECTION(_type)                      0xA1, MICROHID_LOW_BYTE(_type)
#define MICROHID_END_COLLECTION                         0xC0
//-----Items-----



//-----Item flags-----
#define MICROHID_DATA                                   0x00
#define MICROHID_CONSTANT                               0x01
#define MICROHID_ARRAY                                  0x00
#define MICROHID_VARIABLE                               0x02
#define MICROHID_ABSOLUTE                               0x00
#define MICROHID_RELATIVE                               0x04

#define MICROHID_COLLECTION_PHYSICAL                    0x00
#define MICROHID_COLLECTION_APPLICATION                 0x01
#define MICROHID_COLLECTION_LOGICAL                     0x02
//-----Item flags-----



//-----Usage pages-----
#define MICROHID_USAGE_PAGE_GENERIC_DESKTOP             0x01
#define MICROHID_USAGE_PAGE_KEYBOARD                    0x07
#define MICROHID_USAGE_PAGE_LED                         0x08
#define MICROHID_USAGE_PAGE_BUTTON                      0x09
#define MICROHID_USAGE_PAGE_CONSUMER                    0x0C
#define MICROHID_USAGE_PAGE_VENDOR                      0xFF00
//-----Usage pages-----



//-----Usages-----
#define MICROHID_USAGE_POINTER                          0x01
#define MICROHID_USAGE_MOUSE                            0x02
#define MICROHID_USAGE_JOYSTICK                         0x04
#define MICROHID_USAGE_GAMEPAD                          0x05
#define MICROHID_USAGE_KEYBOARD                         0x06
#define MICROHID_USAGE_X                                0x30
#define MICROHID_USAGE_Y                                0x31
#define MICROHID_USAGE_Z                                0x32
#define MICROHID_USAGE_WHEEL                            0x38
#define MICROHID_USAGE_CONSUMER_CONTROL                 0x01
#define MICROHID_USAGE_CONSUMER_AC_PAN                  0x0238
//-----Usages-----



//-----Report templates-----
// Шаблон с Report ID: MICROHID_REPORT_DESCRIPTOR_KEYBOARD(MICROHID_TEMPLATE_REPORT_ID(1))
// Шаблон без Report ID: MICROHID_REPORT_DESCRIPTOR_KEYBOARD()
#define MICROHID_TEMPLATE_REPORT_ID(_id)                MICROHID_REPORT_ID(_id),

// Отчёт 8 байт: modifier, reserved, keycode[6]. Выход: 5 бит LED
#define MICROHID_REPORT_DESCRIPTOR_KEYBOARD(...) \
	MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_GENERIC_DESKTOP), \
	MICROHID_USAGE(MICROHID_USAGE_KEYBOARD), \
	MICROHID_COLLECTION(MICROHID_COLLECTION_APPLICATION), \
		__VA_ARGS__ \
		MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_KEYBOARD), \
		MICROHID_USAGE_MIN(0xE0), \
		MICROHID_USAGE_MAX(0xE7), \
		MICROHID_LOGICAL_MIN(0), \
		MICROHID_LOGICAL_MAX(1), \
		MICROHID_REPORT_COUNT(8), \
		MICROHID_REPORT_SIZE(1), \
		MICROHID_INPUT(MICROHID_DATA | MICROHID_VARIABLE | MICROHID_ABSOLUTE), \
		MICROHID_REPORT_COUNT(1), \
		MICROHID_REPORT_SIZE(8), \
		MICROHID_INPUT(MICROHID_CONSTANT), \
		MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_LED), \
		MICROHID_USAGE_MIN(1), \
		MICROHID_USAGE_MAX(5), \
		MICROHID_REPORT_COUNT(5), \
		MICROHID_REPORT_SIZE(1), \
		MICROHID_OUTPUT(MICROHID_DATA | MICROHID_VARIABLE | MICROHID_ABSOLUTE), \
		MICROHID_REPORT_COUNT(1), \
		MICROHID_REPORT_SIZE(3), \
		MICROHID_OUTPUT(MICROHID_CONSTANT), \
		MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_KEYBOARD), \
		MICROHID_USAGE_MIN(0x00), \
		MICROHID_USAGE_MAX(0xFF), \
		MICROHID_LOGICAL_MIN(0), \
		MICROHID_LOGICAL_MAX_16(0x00FF), \
		MICROHID_REPORT_COUNT(6), \
		MICROHID_REPORT_SIZE(8), \
		MICROHID_INPUT(MICROHID_DATA | MICROHID_ARRAY | MICROHID_ABSOLUTE), \
	MICROHID_END_COLLECTION

// Отчёт 5 байт: buttons, x, y, wheel, pan
#define MICROHID_REPORT_DESCRIPTOR_MOUSE(...) \
	MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_GENERIC_DESKTOP), \
	MICROHID_USAGE(MICROHID_USAGE_MOUSE), \
	MICROHID_COLLECTION(MICROHID_COLLECTION_APPLICATION), \
		__VA_ARGS__ \
		MICROHID_USAGE(MICROHID_USAGE_POINTER), \
		MICROHID_COLLECTION(MICROHID_COLLECTION_PHYSICAL), \
			MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_BUTTON), \
			MICROHID_USAGE_MIN(1), \
			MICROHID_USAGE_MAX(5), \
			MICROHID_LOGICAL_MIN(0), \
			MICROHID_LOGICAL_MAX(1), \
			MICROHID_REPORT_COUNT(5), \
			MICROHID_REPORT_SIZE(1), \
			MICROHID_INPUT(MICROHID_DATA | MICROHID_VARIABLE | MICROHID_ABSOLUTE), \
			MICROHID_REPORT_COUNT(1), \
			MICROHID_REPORT_SIZE(3), \
			MICROHID_INPUT(MICROHID_CONSTANT), \
			MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_GENERIC_DESKTOP), \
			MICROHID_USAGE(MICROHID_USAGE_X), \
			MICROHID_USAGE(MICROHID_USAGE_Y), \
			MICROHID_USAGE(MICROHID_USAGE_WHEEL), \
			MICROHID_LOGICAL_MIN(-127), \
			MICROHID_LOGICAL_MAX(127), \
			MICROHID_REPORT_COUNT(3), \
			MICROHID_REPORT_SIZE(8), \
			MICROHID_INPUT(MICROHID_DATA | MICROHID_VARIABLE | MICROHID_RELATIVE), \
			MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_CONSUMER), \
			MICROHID_USAGE_16(MICROHID_USAGE_CONSUMER_AC_PAN), \
			MICROHID_LOGICAL_MIN(-127), \
			MICROHID_LOGICAL_MAX(127), \
			MICROHID_REPORT_COUNT(1), \
			MICROHID_REPORT_SIZE(8), \
			MICROHID_INPUT(MICROHID_DATA | MICROHID_VARIABLE | MICROHID_RELATIVE), \
		MICROHID_END_COLLECTION, \
	MICROHID_END_COLLECTION

// Отчёт 2 байта: 16-битный usage страницы Consumer
#define MICROHID_REPORT_DESCRIPTOR_CONSUMER(...) \
	MICROHID_USAGE_PAGE(MICROHID_USAGE_PAGE_CONSUMER), \
	MICROHID_USAGE(MICROHID_USAGE_CONSUMER_CONTROL), \
	MICROHID_COLLECTION(MICROHID_COLLECTION_APPLICATION), \
		__VA_ARGS__ \
		MICROHID_LOGICAL_MIN(0), \
		MICROHID_LOGICAL_MAX_16(0x03FF), \
		MICROHID_USAGE_MIN(0x00), \
		MICROHID_USAGE_MAX_16(0x03FF), \
		MICROHID_REPORT_COUNT(1), \
		MICROHID_REPORT_SIZE(16), \
		MICROHID_INPUT(MICROHID_DATA | MICROHID_ARRAY | MICROHID_ABSOLUTE), \
	MICROHID_END_COLLECTION

// Vendor-отчёт: _size байт на вход и _size байт на выход.
// Без Report ID: MICROHID_REPORT_DESCRIPTOR_GENERIC_INOUT(64, ) — запятая обязательна в C99
#define MICROHID_REPORT_DESCRIPTOR_GENERIC_INOUT(_size, ...) \
	MICROHID_USAGE_PAGE_16(MICROHID_USAGE_PAGE_VENDOR), \
	MICROHID_USAGE(0x01), \
	MICROHID_COLLECTION(MICROHID_COLLECTION_APPLICATION), \
		__VA_ARGS__ \
		MICROHID_USAGE(0x02), \
		MICROHID_LOGICAL_MIN(0), \
		MICROHID_LOGICAL_MAX_16(0x00FF), \
		MICROHID_REPORT_SIZE(8), \
		MICROHID_REPORT_COUNT(_size), \
		MICROHID_INPUT(MICROHID_DATA | MICROHID_VARIABLE | MICROHID_ABSOLUTE), \
		MICROHID_USAGE(0x03), \
		MICROHID_LOGICAL_MIN(0), \
		MICROHID_LOGICAL_MAX_16(0x00FF), \
		MICROHID_REPORT_SIZE(8), \
		MICROHID_REPORT_COUNT(_size), \
		MICROHID_OUTPUT(MICROHID_DATA | MICROHID_VARIABLE | MICROHID_ABSOLUTE), \
	MICROHID_END_COLLECTION
//-----Report templates-----



//-----Keyboard modifiers-----
#define MICROHID_KEY_MODIFIER_LEFT_CTRL                 0x01
#define MICROHID_KEY_MODIFIER_LEFT_SHIFT                0x02
#define MICROHID_KEY_MODIFIER_LEFT_ALT                  0x04
#define MICROHID_KEY_MODIFIER_LEFT_GUI                  0x08
#define MICROHID_KEY_MODIFIER_RIGHT_CTRL                0x10
#define MICROHID_KEY_MODIFIER_RIGHT_SHIFT               0x20
#define MICROHID_KEY_MODIFIER_RIGHT_ALT                 0x40
#define MICROHID_KEY_MODIFIER_RIGHT_GUI                 0x80
//-----Keyboard modifiers-----



//-----Keyboard LEDs-----
#define MICROHID_KEYBOARD_LED_NUM_LOCK                  0x01
#define MICROHID_KEYBOARD_LED_CAPS_LOCK                 0x02
#define MICROHID_KEYBOARD_LED_SCROLL_LOCK               0x04
#define MICROHID_KEYBOARD_LED_COMPOSE                   0x08
#define MICROHID_KEYBOARD_LED_KANA                      0x10
//-----Keyboard LEDs-----



//-----Keyboard keycodes-----
#define MICROHID_KEY_NONE                               0x00
#define MICROHID_KEY_A                                  0x04
#define MICROHID_KEY_B                                  0x05
#define MICROHID_KEY_C                                  0x06
#define MICROHID_KEY_D                                  0x07
#define MICROHID_KEY_E                                  0x08
#define MICROHID_KEY_F                                  0x09
#define MICROHID_KEY_G                                  0x0A
#define MICROHID_KEY_H                                  0x0B
#define MICROHID_KEY_I                                  0x0C
#define MICROHID_KEY_J                                  0x0D
#define MICROHID_KEY_K                                  0x0E
#define MICROHID_KEY_L                                  0x0F
#define MICROHID_KEY_M                                  0x10
#define MICROHID_KEY_N                                  0x11
#define MICROHID_KEY_O                                  0x12
#define MICROHID_KEY_P                                  0x13
#define MICROHID_KEY_Q                                  0x14
#define MICROHID_KEY_R                                  0x15
#define MICROHID_KEY_S                                  0x16
#define MICROHID_KEY_T                                  0x17
#define MICROHID_KEY_U                                  0x18
#define MICROHID_KEY_V                                  0x19
#define MICROHID_KEY_W                                  0x1A
#define MICROHID_KEY_X                                  0x1B
#define MICROHID_KEY_Y                                  0x1C
#define MICROHID_KEY_Z                                  0x1D
#define MICROHID_KEY_1                                  0x1E
#define MICROHID_KEY_2                                  0x1F
#define MICROHID_KEY_3                                  0x20
#define MICROHID_KEY_4                                  0x21
#define MICROHID_KEY_5                                  0x22
#define MICROHID_KEY_6                                  0x23
#define MICROHID_KEY_7                                  0x24
#define MICROHID_KEY_8                                  0x25
#define MICROHID_KEY_9                                  0x26
#define MICROHID_KEY_0                                  0x27
#define MICROHID_KEY_ENTER                              0x28
#define MICROHID_KEY_ESCAPE                             0x29
#define MICROHID_KEY_BACKSPACE                          0x2A
#define MICROHID_KEY_TAB                                0x2B
#define MICROHID_KEY_SPACE                              0x2C
#define MICROHID_KEY_MINUS                              0x2D
#define MICROHID_KEY_EQUAL                              0x2E
#define MICROHID_KEY_BRACKET_LEFT                       0x2F
#define MICROHID_KEY_BRACKET_RIGHT                      0x30
#define MICROHID_KEY_BACKSLASH                          0x31
#define MICROHID_KEY_SEMICOLON                          0x33
#define MICROHID_KEY_APOSTROPHE                         0x34
#define MICROHID_KEY_GRAVE                              0x35
#define MICROHID_KEY_COMMA                              0x36
#define MICROHID_KEY_PERIOD                             0x37
#define MICROHID_KEY_SLASH                              0x38
#define MICROHID_KEY_CAPS_LOCK                          0x39
#define MICROHID_KEY_F1                                 0x3A
#define MICROHID_KEY_F2                                 0x3B
#define MICROHID_KEY_F3                                 0x3C
#define MICROHID_KEY_F4                                 0x3D
#define MICROHID_KEY_F5                                 0x3E
#define MICROHID_KEY_F6                                 0x3F
#define MICROHID_KEY_F7                                 0x40
#define MICROHID_KEY_F8                                 0x41
#define MICROHID_KEY_F9                                 0x42
#define MICROHID_KEY_F10                                0x43
#define MICROHID_KEY_F11                                0x44
#define MICROHID_KEY_F12                                0x45
#define MICROHID_KEY_PRINT_SCREEN                       0x46
#define MICROHID_KEY_SCROLL_LOCK                        0x47
#define MICROHID_KEY_PAUSE                              0x48
#define MICROHID_KEY_INSERT                             0x49
#define MICROHID_KEY_HOME                               0x4A
#define MICROHID_KEY_PAGE_UP                            0x4B
#define MICROHID_KEY_DELETE                             0x4C
#define MICROHID_KEY_END                                0x4D
#define MICROHID_KEY_PAGE_DOWN                          0x4E
#define MICROHID_KEY_ARROW_RIGHT                        0x4F
#define MICROHID_KEY_ARROW_LEFT                         0x50
#define MICROHID_KEY_ARROW_DOWN                         0x51
#define MICROHID_KEY_ARROW_UP                           0x52
#define MICROHID_KEY_NUM_LOCK                           0x53
//-----Keyboard keycodes-----



//-----Mouse buttons-----
#define MICROHID_MOUSE_BUTTON_LEFT                      0x01
#define MICROHID_MOUSE_BUTTON_RIGHT                     0x02
#define MICROHID_MOUSE_BUTTON_MIDDLE                    0x04
#define MICROHID_MOUSE_BUTTON_BACKWARD                  0x08
#define MICROHID_MOUSE_BUTTON_FORWARD                   0x10
//-----Mouse buttons-----



//-----Consumer usages-----
#define MICROHID_CONSUMER_NONE                          0x0000
#define MICROHID_CONSUMER_SCAN_NEXT                     0x00B5
#define MICROHID_CONSUMER_SCAN_PREVIOUS                 0x00B6
#define MICROHID_CONSUMER_STOP                          0x00B7
#define MICROHID_CONSUMER_PLAY_PAUSE                    0x00CD
#define MICROHID_CONSUMER_MUTE                          0x00E2
#define MICROHID_CONSUMER_VOLUME_UP                     0x00E9
#define MICROHID_CONSUMER_VOLUME_DOWN                   0x00EA
//-----Consumer usages-----

#endif

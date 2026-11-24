CC       ?= gcc
CXX      ?= g++
BUILD    ?= build
CFLAGS   := -std=c99 -Wall -Wextra -Wpedantic -Wshadow -Werror -g -fsanitize=address,undefined
INCLUDES := -I.. -I../Examples/STM32F103/Applications/Device

.PHONY: all test clean

all: test

test: $(BUILD)/MicroHIDTest $(BUILD)/Device.o $(BUILD)/HeaderCpp.ok
	$(BUILD)/MicroHIDTest

$(BUILD)/MicroHIDTest: MicroHIDTest.c ../MicroHID.c ../MicroHID.h ../MicroHIDReport.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) MicroHIDTest.c ../MicroHID.c -o $@

# Пример приложения собирается на хосте: он не зависит от HAL
$(BUILD)/Device.o: ../Examples/STM32F103/Applications/Device/Device.c | $(BUILD)
	$(CC) $(CFLAGS) -Wconversion $(INCLUDES) -c $< -o $@

# Заголовок должен компилироваться в C++ (unit-тесты на GoogleTest)
$(BUILD)/HeaderCpp.ok: ../MicroHID.h ../MicroHIDReport.h | $(BUILD)
	echo '#include "MicroHID.h"' | $(CXX) -std=c++11 -Wall -Wextra -Werror -x c++ -fsyntax-only $(INCLUDES) -
	touch $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)

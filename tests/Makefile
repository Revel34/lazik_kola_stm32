# Testy hosta czystych modułów (bez HAL). Uruchom: make   (oczekiwane: "N checks, 0 failures")
CC      ?= gcc
CFLAGS  := -std=c11 -O1 -g -Wall -Wextra -Werror -Wconversion -Wno-sign-conversion -Wshadow -I../App/Inc
LDLIBS  := -lm
PURE    := can_proto kinematics cmd_timeout ring_buf drive_ctrl hbridge motor_map status_led
SRCS    := $(addprefix ../App/Src/,$(addsuffix .c,$(PURE))) $(wildcard test_*.c)
BIN     := build/run_tests

all: $(BIN)
	./$(BIN)

$(BIN): $(SRCS) $(wildcard ../App/Inc/*.h) test.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRCS) -o $@ $(LDLIBS)

# Test krzyżowy z prawdziwym nagłówkiem ROS 2 (stm_protocol.hpp)
ROVER_WS ?= $(HOME)/gemini_plan/rover_ws
compat: ../App/Src/can_proto.c test_ros_compat.cpp
	@mkdir -p build
	$(CC) -std=c11 -O1 -Wall -Wextra -Werror -I../App/Inc -c ../App/Src/can_proto.c -o build/can_proto_c.o
	$(CXX) -std=c++17 -O1 -Wall -Wextra -Werror -I../App/Inc -I$(ROVER_WS)/src/pds_control/include \
	    test_ros_compat.cpp build/can_proto_c.o -o build/ros_compat -lm
	./build/ros_compat

clean:
	rm -rf build

.PHONY: all clean compat

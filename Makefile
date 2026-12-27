all: build-one

debug:
	@$(MAKE) --no-print-directory BUILD=debug build-one

release:
	@$(MAKE) --no-print-directory BUILD=release build-one

indent:
	indent -linux $(SRC) $(TEST_SRC_CPP) $(TEST_SRC_FAKE_C) $(H)

clean:
	rm -rf build/ $(BAK)

LIB_NAME := STM32F4
BUILD ?= debug
BUILD_DIR := build/$(BUILD)
CPPUTEST_HOME := external/cpputest
CPPUTEST_LIB_DIR ?= $(CPPUTEST_HOME)/cpputest_build/src
CPPUTEST_BUILD := $(CPPUTEST_HOME)/cpputest_build
CPPUTEST_LIBS := $(CPPUTEST_LIB_DIR)/CppUTest/libCppUTest.a \
		 $(CPPUTEST_LIB_DIR)/CppUTestExt/libCppUTestExt.a

TOOL_DIR ?= /opt/arm-gnu-toolchain-16.2.rel1-x86_64-arm-none-eabi/bin
CC := $(TOOL_DIR)/arm-none-eabi-gcc
AR := $(TOOL_DIR)/arm-none-eabi-ar
CPP_HOST := g++
CC_HOST := gcc
TEST_DIR := test
TEST_BUILD_DIR := build/test
TEST_BIN := $(TEST_BUILD_DIR)/all_tests

SRC := $(wildcard drivers/*.c core/*.c)
H := $(wildcard Inc/drivers/*.h Inc/core/*.h)
BAK := $(wildcard Inc/drivers/*.h~ Inc/core/*.h~ drivers/*.c~ core/*.c~ test/*.cpp~ test/unit/*.cpp~ test/fakes/*.cpp~)
OBJ := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRC))
DIRS := $(sort $(dir $(OBJ)))
TEST_SRC_CPP := $(shell find $(TEST_DIR) -name '*.cpp' 2> /dev/null)
TEST_SRC_FAKE_C := $(shell find $(TEST_DIR)/fakes -name '*.c' 2> /dev/null)
TEST_OBJ := $(patsubst %.c,$(TEST_BUILD_DIR)/%.o,$(TEST_SRC) $(TEST_SRC_FAKE_C)) \
            $(patsubst %.cpp,$(TEST_BUILD_DIR)/%.o,$(TEST_SRC_CPP))

# Currently tested modules
# Add modules here
TEST_SRC := drivers/gpio.c

CFLAGS_COMMON := \
  -mcpu=cortex-m4 \
  -std=gnu11 \
  -DSTM32 -DSTM32F4 -DSTM32F401RCTx \
  -IInc \
  -ffunction-sections \
  -fdata-sections \
  -Wall -Wextra -Wfatal-errors\
  -mfpu=fpv4-sp-d16 \
  -mfloat-abi=hard \
  -mthumb

TEST_COMMON := \
	       -IInc -I$(TEST_DIR) \
	       -I$(CPPUTEST_HOME)/include \
	       -Wall -Wextra \
	       -g -O0 \
	       -MMD -MP \
	       -DUNIT_TEST \
	       -fsanitize=undefined

CFLAGS_DEBUG := -O0 -g3 -DDEBUG
CFLAGS_RELEASE := -O2 -DNDEBUG
TEST_CFLAGS := -std=gnu11 -include CppUTest/MemoryLeakDetectorMallocMacros.h
TEST_CPPFLAGS := -std=gnu++14
TEST_LDFLAGS := -fsanitize=undefined \
		 -L$(CPPUTEST_LIB_DIR)/CppUTestExt \
		 -L$(CPPUTEST_LIB_DIR)/CppUTest \
		 -lCppUTestExt -lCppUTest

ifeq ($(BUILD), debug)
    CFLAGS := $(CFLAGS_COMMON) $(CFLAGS_DEBUG)
else ifeq ($(BUILD), release)
    CFLAGS := $(CFLAGS_COMMON) $(CFLAGS_RELEASE)
else
    $(error Unknown BUILD=$(BUILD))
endif

build-one: $(BUILD_DIR)/lib$(LIB_NAME).a

$(DIRS):
	mkdir -p $@

$(BUILD_DIR)/%.o: %.c | $(DIRS)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/lib$(LIB_NAME).a: $(OBJ)
	$(AR) rcs $@ $^

# Test targets

test: build-test
	./$(TEST_BIN) -c -v

build-test: $(TEST_BIN)

$(CPPUTEST_LIBS):
	cmake -S $(CPPUTEST_HOME) -B $(CPPUTEST_BUILD) -DTESTS=OFF
	cmake --build $(CPPUTEST_BUILD) -j

$(TEST_BIN): $(TEST_OBJ) $(CPPUTEST_LIBS)
	@mkdir -p $(dir $@)
	$(CPP_HOST) $(TEST_OBJ) -o $@ $(TEST_LDFLAGS)

$(TEST_BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC_HOST) $(TEST_COMMON) $(TEST_CFLAGS) -c $< -o $@

$(TEST_BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CPP_HOST) $(TEST_COMMON) $(TEST_CPPFLAGS) -c $< -o $@

-include $(TEST_OBJ:.o=.d)

.PHONY: all clean debug release test build-test

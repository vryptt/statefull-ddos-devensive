# ==================== ADVANCED MODULAR MAKEFILE ====================

# Compiler and tools
CC = gcc
AR = ar
STRIP = strip

# Directories
SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
LIB_DIR = lib
BIN_DIR = bin
TEST_DIR = tests
CONFIG_DIR = config
SCRIPT_DIR = scripts

# Project info
PROJECT_NAME = ddos_protection
VERSION = 2.0.0
TARGET = $(BIN_DIR)/$(PROJECT_NAME)
STATIC_LIB = $(LIB_DIR)/lib$(PROJECT_NAME).a
SHARED_LIB = $(LIB_DIR)/lib$(PROJECT_NAME).so.$(VERSION)

# Compiler flags
CFLAGS_BASE = -Wall -Wextra -std=c99 -D_POSIX_C_SOURCE=200809L -D_GNU_SOURCE
CFLAGS_DEBUG = $(CFLAGS_BASE) -g -DDEBUG -fsanitize=address -fno-omit-frame-pointer
CFLAGS_RELEASE = $(CFLAGS_BASE) -O3 -march=native -DNDEBUG -flto
CFLAGS_PROFILE = $(CFLAGS_RELEASE) -pg -fprofile-arcs -ftest-coverage

# Include paths
INCLUDES = -I$(INC_DIR) -I$(SRC_DIR)

# Libraries
LIBS_BASE = -lpthread -lm -lrt
LIBS_SSL = -lssl -lcrypto
LIBS_OPTIONAL = $(LIBS_SSL)
LIBS_DEBUG = $(LIBS_BASE) $(LIBS_OPTIONAL) -fsanitize=address
LIBS_RELEASE = $(LIBS_BASE) $(LIBS_OPTIONAL) -flto
LIBS_PROFILE = $(LIBS_BASE) $(LIBS_OPTIONAL) -pg

# Source files by module
CORE_SOURCES = $(wildcard $(SRC_DIR)/core/*.c)
NETWORK_SOURCES = $(wildcard $(SRC_DIR)/network/*.c)
DETECTION_SOURCES = $(wildcard $(SRC_DIR)/detection/*.c)
PROTECTION_SOURCES = $(wildcard $(SRC_DIR)/protection/*.c)
UTILS_SOURCES = $(wildcard $(SRC_DIR)/utils/*.c)
MAIN_SOURCE = $(SRC_DIR)/main.c

# All library sources (excluding main.c)
LIB_SOURCES = $(CORE_SOURCES) $(NETWORK_SOURCES) $(DETECTION_SOURCES) \
              $(PROTECTION_SOURCES) $(UTILS_SOURCES)

# All sources
ALL_SOURCES = $(LIB_SOURCES) $(MAIN_SOURCE)

# Object files
CORE_OBJECTS = $(CORE_SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
NETWORK_OBJECTS = $(NETWORK_SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DETECTION_OBJECTS = $(DETECTION_SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
PROTECTION_OBJECTS = $(PROTECTION_SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
UTILS_OBJECTS = $(UTILS_SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
MAIN_OBJECT = $(OBJ_DIR)/main.o

# All library objects
LIB_OBJECTS = $(CORE_OBJECTS) $(NETWORK_OBJECTS) $(DETECTION_OBJECTS) \
              $(PROTECTION_OBJECTS) $(UTILS_OBJECTS)

# All objects
ALL_OBJECTS = $(LIB_OBJECTS) $(MAIN_OBJECT)

# Test sources and objects
TEST_SOURCES = $(wildcard $(TEST_DIR)/*.c)
TEST_OBJECTS = $(TEST_SOURCES:$(TEST_DIR)/%.c=$(OBJ_DIR)/test_%.o)
TEST_TARGETS = $(TEST_SOURCES:$(TEST_DIR)/%.c=$(BIN_DIR)/test_%)

# Default build type
BUILD_TYPE ?= release

# Set flags based on build type
ifeq ($(BUILD_TYPE), debug)
    CFLAGS = $(CFLAGS_DEBUG)
    LIBS = $(LIBS_DEBUG)
else ifeq ($(BUILD_TYPE), profile)
    CFLAGS = $(CFLAGS_PROFILE)
    LIBS = $(LIBS_PROFILE)
else
    CFLAGS = $(CFLAGS_RELEASE)
    LIBS = $(LIBS_RELEASE)
endif

# Colors for output
COLOR_RED = \033[0;31m
COLOR_GREEN = \033[0;32m
COLOR_YELLOW = \033[1;33m
COLOR_BLUE = \033[0;34m
COLOR_PURPLE = \033[0;35m
COLOR_CYAN = \033[0;36m
COLOR_WHITE = \033[1;37m
COLOR_NC = \033[0m # No Color

# Default target
.DEFAULT_GOAL := all

# Phony targets
.PHONY: all clean install uninstall test check benchmark profile \
        debug release static shared docs help init dirs \
        lint format analyze coverage docker

# ==================== MAIN BUILD TARGETS ====================

all: dirs $(TARGET)

$(TARGET): $(LIB_OBJECTS) $(MAIN_OBJECT) | dirs
	@echo -e "$(COLOR_BLUE)[LINK]$(COLOR_NC) $@"
	@$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
	@echo -e "$(COLOR_GREEN)✓ Build complete: $@$(COLOR_NC)"

# Static library
static: $(STATIC_LIB)

$(STATIC_LIB): $(LIB_OBJECTS
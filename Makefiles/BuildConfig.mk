# Makefiles/BuildConfig.mk
# Astar Project
# Copyright (C) 2026 Astar Developer kljj04

CXX := clang++
LD := clang++
CLANG_FORMAT := clang-format

SOURCE_DIR := Astar
INCLUDE_DIR := Astar/Include Astar/Common
BUILD_DIR := Build
OBJECT_DIR := $(BUILD_DIR)/Objects

TARGET := $(BUILD_DIR)/Astar

CXXFLAGS := -std=c++20 -O2 -Wall -Wextra $(addprefix -I,$(INCLUDE_DIR))
LDFLAGS := -fuse-ld=lld

rwildcard = $(foreach Dir,$(wildcard $1*),$(call rwildcard,$(Dir)/,$2) $(filter $(subst *,%,$2),$(Dir)))

SOURCES := $(sort $(call rwildcard,$(SOURCE_DIR)/,*.cpp))

OBJECTS := $(patsubst $(SOURCE_DIR)/%.cpp,$(OBJECT_DIR)/%.o,$(SOURCES))

DEPENDENCIES := $(OBJECTS:.o=.d)
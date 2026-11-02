# Makefiles/Makefile
# Astar Project
# Copyright (C) 2026 Astar Developer kljj04

.DEFAULT_GOAL := All

.PHONY: All Clean Rebuild Run Format

MAKEFLAGS += --no-print-directory --silent --output-sync=target

CXX := clang++
LD := clang++
CLANG_FORMAT := clang-format

MAKEFILE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
PROJECT_DIR := $(abspath $(MAKEFILE_DIR)/..)

SOURCE_DIR := $(PROJECT_DIR)/Astar
INCLUDE_DIR := $(PROJECT_DIR)/Astar/Include $(PROJECT_DIR)/Astar/Common
BUILD_DIR := $(PROJECT_DIR)/Build
OBJECT_DIR := $(BUILD_DIR)/Objects

TARGET := $(BUILD_DIR)/Astar
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra $(addprefix -I,$(INCLUDE_DIR))
LDFLAGS := -fuse-ld=lld

rwildcard = $(foreach Dir,$(wildcard $1*),$(call rwildcard,$(Dir)/,$2) $(filter $(subst *,%,$2),$(Dir)))

SOURCES := $(sort $(call rwildcard,$(SOURCE_DIR)/,*.cpp))

OBJECTS := $(patsubst $(SOURCE_DIR)/%.cpp,$(OBJECT_DIR)/%.o,$(SOURCES))

DEPENDENCIES := $(OBJECTS:.o=.d)

QT_MODULES := Qt6Widgets

PKG_CONFIG := pkg-config

QT_CFLAGS := $(shell $(PKG_CONFIG) --cflags $(QT_MODULES))
QT_LIBS := $(shell $(PKG_CONFIG) --libs $(QT_MODULES))

QT_MOC := $(shell $(PKG_CONFIG) --variable=host_bins Qt6Core)/moc
QT_UIC := $(shell $(PKG_CONFIG) --variable=host_bins Qt6Widgets)/uic
QT_RCC := $(shell $(PKG_CONFIG) --variable=host_bins Qt6Core)/rcc

QT_GENERATED_DIR := $(BUILD_DIR)/Generated
QT_MOC_DIR := $(QT_GENERATED_DIR)/MOC
QT_UIC_DIR := $(QT_GENERATED_DIR)/UIC
QT_RCC_DIR := $(QT_GENERATED_DIR)/RCC

QT_HEADER_DIRS := $(SOURCE_DIR) $(INCLUDE_DIR)

QT_HEADERS := $(shell find $(QT_HEADER_DIRS) -type f \( -name '*.h' -o -name '*.hpp' \) 2>/dev/null | LC_ALL=C sort)

QT_MOC_HEADERS := $(if $(strip $(QT_HEADERS)),$(shell grep -lE '^[[:space:]]*Q_OBJECT([[:space:]]|$$)' $(QT_HEADERS) </dev/null 2>/dev/null))

QT_UI_FILES := $(shell find $(SOURCE_DIR) -type f -name '*.ui' 2>/dev/null | LC_ALL=C sort)
QT_QRC_FILES := $(shell find $(SOURCE_DIR) -type f -name '*.qrc' 2>/dev/null | LC_ALL=C sort)

QT_MOC_SOURCES := $(addprefix $(QT_MOC_DIR)/,$(addsuffix .cpp,$(QT_MOC_HEADERS)))
QT_MOC_OBJECTS := $(QT_MOC_SOURCES:.cpp=.o)

QT_UIC_HEADERS := $(addprefix $(QT_UIC_DIR)/,$(addsuffix .h,$(QT_UI_FILES)))

QT_RCC_SOURCES := $(addprefix $(QT_RCC_DIR)/,$(addsuffix .cpp,$(QT_QRC_FILES)))
QT_RCC_OBJECTS := $(QT_RCC_SOURCES:.cpp=.o)

CXXFLAGS += $(QT_CFLAGS) -I$(QT_UIC_DIR)
LDLIBS += $(QT_LIBS)

OBJECTS += $(QT_MOC_OBJECTS) $(QT_RCC_OBJECTS)
DEPENDENCIES += $(QT_MOC_OBJECTS:.o=.d) $(QT_RCC_OBJECTS:.o=.d)

ESC := $(shell printf '\033')
RESET := $(ESC)[0m

COLOR_CXX := $(ESC)[38;2;100;180;255m
COLOR_MOC := $(ESC)[38;2;190;140;255m
COLOR_UIC := $(ESC)[38;2;255;190;100m
COLOR_RCC := $(ESC)[38;2;100;220;190m
COLOR_LINK := $(ESC)[38;2;120;220;120m
COLOR_CLEAN := $(ESC)[38;2;255;120;120m
COLOR_FORMAT := $(ESC)[38;2;255;190;100m

$(TARGET): $(OBJECTS)
	@mkdir -p $(dir $@)
	@printf '$(COLOR_LINK)[LINK]$(RESET) %s\n' '$@'
	@$(LD) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

$(OBJECT_DIR)/%.o: $(SOURCE_DIR)/%.cpp | $(QT_UIC_HEADERS)
	@mkdir -p $(dir $@)
	@printf '$(COLOR_CXX)[CXX]$(RESET) %s\n' '$<'
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(QT_MOC_DIR)/%.cpp: %
	@mkdir -p $(dir $@)
	@printf '$(COLOR_MOC)[MOC]$(RESET) %s\n' '$<'
	@$(QT_MOC) $(QT_CFLAGS) $(addprefix -I,$(INCLUDE_DIR)) $< -o $@

$(QT_MOC_DIR)/%.o: $(QT_MOC_DIR)/%.cpp | $(QT_UIC_HEADERS)
	@mkdir -p $(dir $@)
	@printf '$(COLOR_CXX)[CXX]$(RESET) %s\n' '$<'
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(QT_UIC_DIR)/%.h: %
	@mkdir -p $(dir $@)
	@printf '$(COLOR_UIC)[UIC]$(RESET) %s\n' '$<'
	@$(QT_UIC) $< -o $@

$(QT_RCC_DIR)/%.cpp: %
	@mkdir -p $(dir $@)
	@printf '$(COLOR_RCC)[RCC]$(RESET) %s\n' '$<'
	@$(QT_RCC) $< -o $@

$(QT_RCC_DIR)/%.o: $(QT_RCC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	@printf '$(COLOR_CXX)[CXX]$(RESET) %s\n' '$<'
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

Clean:
	@printf '$(COLOR_CLEAN)[CLEAN]$(RESET) %s\n' '$(BUILD_DIR)'
	@rm -rf $(BUILD_DIR)

Run: $(TARGET)
	@QT_QPA_PLATFORM=xcb "$(TARGET)"

Format:
	@printf '$(COLOR_FORMAT)[FORMAT]$(RESET) Astar\n'
	@find $(SOURCE_DIR) $(INCLUDE_DIR) -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) -exec $(CLANG_FORMAT) -i {} +

All: $(TARGET)

Rebuild:
	@$(MAKE) -f "$(MAKEFILE_DIR)/Makefile" Clean
	@$(MAKE) -f "$(MAKEFILE_DIR)/Makefile" All

-include $(DEPENDENCIES)
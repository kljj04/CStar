# Makefiles/Qt.mk
# Astar Project
# Copyright (C) 2026 Astar Developer kljj04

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

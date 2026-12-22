# Makefiles/Config.mk
# CStar Project
# Copyright (C) 2026 CStar Developer kljj04

.DEFAULT_GOAL := All

MAKEFLAGS += --no-print-directory --silent --output-sync=target

PLATFORM     ?= LINUX
FRAMEWORK    ?= SDL3

CC           := clang
LD           := ld.lld
AR           := llvm-ar
CLANG_FORMAT := clang-format-21
PKG_CONFIG   := pkg-config

RWildcard     = $(foreach d,$(wildcard $(1:=/*)),$(call RWildcard,$d,$2) $(filter $(subst *,%,$2),$d))

DEPFLAGS     := -MMD -MP

ifeq ($(FRAMEWORK),GTK4)
PACKAGES     := gtk4
else ifeq ($(FRAMEWORK),SDL3)
PACKAGES     := sdl3 sdl3-ttf sdl3-image
else
$(error Unsupported Framework: $(FRAMEWORK))
endif

ifeq ($(PLATFORM),LINUX)
CSTAR_TARGET := Build/Binaries/LINUX/$(FRAMEWORK)/CStar
else ifeq ($(PLATFORM),WINDOWS)
CSTAR_TARGET := Build/Binaries/WINDOWS/$(FRAMEWORK)/CStar.exe
else
$(error Unsupported Platform: $(PLATFORM))
endif

CSTAR_LOCAL_SRCS := $(call RWildcard,CStar,*.c)
CSTAR_HEADERS    := $(call RWildcard,CStar,*.h)
CSTAR_SRCS       := $(CSTAR_LOCAL_SRCS) $(CPM_SOURCES)
CSTAR_OBJS       := $(patsubst %.c,Build/Objects/$(PLATFORM)/$(FRAMEWORK)/%.o,$(CSTAR_SRCS))
CSTAR_DEPS       := $(CSTAR_OBJS:.o=.d)

CSTAR_CFLAGS  := -std=gnu23 -Wall -Wextra -Wunused-variable -fcolor-diagnostics \
                 $(DEPFLAGS) -ICommon -ICStar/Include $(CPM_INCLUDES) \
                 -DCSTAR_FRAMEWORK_$(FRAMEWORK) -DCSTAR_PLATFORM_$(PLATFORM)

CSTAR_LDFLAGS := -fuse-ld=lld
CSTAR_LDLIBS  :=

FORMAT_EXCLUDE_SRCS :=
FORMAT_ALL_SRCS     := $(call RWildcard,Common,*.h) \
                       $(CSTAR_LOCAL_SRCS) $(CSTAR_HEADERS)
FORMAT_SRCS         := $(filter-out $(FORMAT_EXCLUDE_SRCS),$(FORMAT_ALL_SRCS))

ESC          := $(shell printf '\033')
RESET        := $(ESC)[0m

COLOR_CC     := $(ESC)[38;2;100;180;255m
COLOR_LINK   := $(ESC)[38;2;120;220;120m
COLOR_CLEAN  := $(ESC)[38;2;255;120;120m
COLOR_FORMAT := $(ESC)[38;2;255;190;100m
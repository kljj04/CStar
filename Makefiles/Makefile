# Makefiles/Makefile
# Astar Project
# Copyright (C) 2026 Astar Developer kljj04

.DEFAULT_GOAL := All

.PHONY: All Clean Rebuild Run Format

MAKEFLAGS += --no-print-directory --silent --output-sync=target

include Makefiles/BuildConfig.mk
include Makefiles/Qt.mk
include Makefiles/Rules.mk

All: $(TARGET)

Rebuild:
	$(MAKE) -f Makefiles/Makefile Clean
	$(MAKE) -f Makefiles/Makefile All
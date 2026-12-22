# Makefiles/Makefile
# CStar Project
# Copyright (C) 2026 CStar Developer kljj04

include Makefiles/CPMCONF.mk
include Makefiles/Config.mk
include Makefiles/Utils.mk
ifeq ($(PLATFORM),LINUX)
include Makefiles/Linux.mk
else ifeq ($(PLATFORM),WINDOWS)
include Makefiles/Windows.mk
endif

.PHONY: All Clean Format BuildLinux BuildWindows BuildAll
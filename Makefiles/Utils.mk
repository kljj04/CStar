# Makefiles/Utils.mk
# CStar Project
# Copyright (C) 2026 CStar Developer kljj04

Clean:
	@printf '$(COLOR_CLEAN)[CLEAN]$(RESET) Build\n'
	@rm -rf Build

Format:
	@printf '$(COLOR_FORMAT)[FORMAT]$(RESET) CStar\n'
	@$(CLANG_FORMAT) -i $(FORMAT_SRCS)

BuildLinux:
	@$(MAKE) -f Makefiles/Makefile PLATFORM=LINUX All

BuildWindows:
	@$(MAKE) -f Makefiles/Makefile PLATFORM=WINDOWS All

BuildAll: BuildLinux BuildWindows
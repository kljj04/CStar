# Makefiles/Linux.mk
# CStar Project
# Copyright (C) 2026 CStar Developer kljj04

CSTAR_CFLAGS += --target=x86_64-linux-gnu
CSTAR_CFLAGS += $(shell $(PKG_CONFIG) --cflags $(PACKAGES) fontconfig)

CSTAR_LDFLAGS += --target=x86_64-linux-gnu
CSTAR_LDLIBS  += $(shell $(PKG_CONFIG) --libs $(PACKAGES) fontconfig)

All: $(CSTAR_TARGET)

$(CSTAR_TARGET): $(CSTAR_OBJS)
	@mkdir -p $(dir $@)
	@printf '$(COLOR_LINK)[LINK]$(RESET) %s\n' '$@'
	@$(CC) $(CSTAR_LDFLAGS) $(CSTAR_OBJS) $(CSTAR_LDLIBS) -o $@

Build/Objects/$(PLATFORM)/$(FRAMEWORK)/%.o: %.c
	@mkdir -p $(dir $@)
	@printf '$(COLOR_CC)[CC]$(RESET) %s\n' '$<'
	@$(CC) $(CSTAR_CFLAGS) -c $< -o $@

-include $(CSTAR_DEPS)
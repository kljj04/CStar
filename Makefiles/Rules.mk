# Makefiles/Rules.mk
# Astar Project
# Copyright (C) 2026 Astar Developer kljj04

$(TARGET): $(OBJECTS)
	@mkdir -p $(dir $@)
	@echo "[LINK] $@"
	@$(LD) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

$(OBJECT_DIR)/%.o: $(SOURCE_DIR)/%.cpp | $(QT_UIC_HEADERS)
	@mkdir -p $(dir $@)
	@echo "[CXX] $<"
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(QT_MOC_DIR)/%.cpp: %
	@mkdir -p $(dir $@)
	@echo "[MOC] $<"
	@$(QT_MOC) $(QT_CFLAGS) $(addprefix -I,$(INCLUDE_DIR)) $< -o $@

$(QT_MOC_DIR)/%.o: $(QT_MOC_DIR)/%.cpp | $(QT_UIC_HEADERS)
	@mkdir -p $(dir $@)
	@echo "[CXX] $<"
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(QT_UIC_DIR)/%.h: %
	@mkdir -p $(dir $@)
	@echo "[UIC] $<"
	@$(QT_UIC) $< -o $@

$(QT_RCC_DIR)/%.cpp: %
	@mkdir -p $(dir $@)
	@echo "[RCC] $<"
	@$(QT_RCC) $< -o $@

$(QT_RCC_DIR)/%.o: $(QT_RCC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	@echo "[CXX] $<"
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

Clean:
	@echo "[CLEAN] $(BUILD_DIR)"
	@rm -rf $(BUILD_DIR)

Run: $(TARGET)
	@./$(TARGET)

Format:
	@echo "[FORMAT] Astar"
	@find $(SOURCE_DIR) $(INCLUDE_DIR) -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) -exec $(CLANG_FORMAT) -i {} +

-include $(DEPENDENCIES)

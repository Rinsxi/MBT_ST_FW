# Root Makefile - Build orchestrator
# Delegates to configuration-specific build directories (Release, Debug, etc.)

.PHONY: release debug clean help

help:
	@echo "Firmware Build System - Multiple Configurations"
	@echo ""
	@echo "Usage: make [target]"
	@echo ""
	@echo "Targets:"
	@echo "  release      - Build optimized Release configuration"
	@echo "  debug        - Build Debug configuration with full symbols"
	@echo "  clean        - Remove all generated artifacts from both configs"
	@echo "  help         - Show this help message"
	@echo ""
	@echo "Examples:"
	@echo "  make release"
	@echo "  make debug"
	@echo "  make clean"

release:
	$(MAKE) -C Release all

debug:
	$(MAKE) -C Debug all

clean:
	$(MAKE) -C Release clean
	$(MAKE) -C Debug clean

# Default target
.DEFAULT_GOAL := help

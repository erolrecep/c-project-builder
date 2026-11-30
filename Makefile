# ==============================================================================
# Makefile for C Project Builder (CPB) v2.0 — RCRE-Powered ISO C23
# License: GNU AGPL-3.0 / Commercial
# ==============================================================================

.DEFAULT_GOAL := help

CC ?= cc
CFLAGS ?= -std=c2x -Wall -Wextra -Wpedantic -O2 -ffp-contract=off
CFLAGS += -Iinclude -Iassets/rcre
SAN_FLAGS ?= -std=c2x -Wall -Wextra -Wpedantic -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude -Iassets/rcre -Iassets/test-frameworks/rcre -ffp-contract=off
CPB_LIBS = -lm -lpthread

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
    CFLAGS += -D_GNU_SOURCE
    SAN_FLAGS += -D_GNU_SOURCE
endif

SRCDIR = src
BUILDDIR = build
TARGET = $(BUILDDIR)/cpb
UNIT_BIN = $(BUILDDIR)/test_cpb_unit

CORE_SOURCES = \
	$(SRCDIR)/rcre_impl.c \
	$(SRCDIR)/cpb_fs.c \
	$(SRCDIR)/config.c \
	$(SRCDIR)/registry.c \
	$(SRCDIR)/probes.c \
	$(SRCDIR)/makefile_gen.c \
	$(SRCDIR)/project.c \
	$(SRCDIR)/project_mgmt.c \
	$(SRCDIR)/commands.c

MAIN_SOURCE = $(SRCDIR)/main.c
SOURCES = $(CORE_SOURCES) $(MAIN_SOURCE)
OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(BUILDDIR)/%.o)
UNIT_CORE_OBJECTS = $(CORE_SOURCES:$(SRCDIR)/%.c=$(BUILDDIR)/san_%.o)

RCRE_REPO ?= ../rcre

.PHONY: all clean test test-unit test-e2e install install-user uninstall uninstall-user sync-rcre run help

all: $(TARGET)

$(BUILDDIR):
	@mkdir -p $(BUILDDIR)

$(TARGET): $(OBJECTS) | $(BUILDDIR)
	$(CC) $(OBJECTS) $(CPB_LIBS) -o $@

$(BUILDDIR)/%.o: $(SRCDIR)/%.c include/cpb.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

# ASan/UBSan unit test suite (using RCRE test_framework.h)
$(BUILDDIR)/san_%.o: $(SRCDIR)/%.c include/cpb.h | $(BUILDDIR)
	$(CC) $(SAN_FLAGS) -c $< -o $@

$(UNIT_BIN): tests/test_cpb_unit.c $(UNIT_CORE_OBJECTS) | $(BUILDDIR)
	$(CC) $(SAN_FLAGS) tests/test_cpb_unit.c $(UNIT_CORE_OBJECTS) $(CPB_LIBS) -o $@

test-unit: $(UNIT_BIN)
	@./$(UNIT_BIN)

test-e2e: $(TARGET)
	@bash tests/run_e2e.sh ./$(TARGET)

test: test-unit test-e2e

# Sync RCRE amalgamation profiles, test framework, and license from sibling ../rcre
sync-rcre:
	@echo "Syncing RCRE profiles from $(RCRE_REPO)..."
	@python3 $(RCRE_REPO)/scripts/amalgamate.py --profile=core --out assets/rcre/rcre_core.h
	@python3 $(RCRE_REPO)/scripts/amalgamate.py --profile=cv   --out assets/rcre/rcre_cv.h
	@python3 $(RCRE_REPO)/scripts/amalgamate.py --profile=ds   --out assets/rcre/rcre_ds.h
	@python3 $(RCRE_REPO)/scripts/amalgamate.py --profile=full --out assets/rcre/rcre.h
	@cp $(RCRE_REPO)/tests/test_framework.h assets/test-frameworks/rcre/test_framework.h
	@cp $(RCRE_REPO)/LICENSE assets/rcre/LICENSE.RCRE
	@echo "✓ RCRE assets synced successfully."

install-user: $(TARGET)
	@echo "Installing CPB v2.0 to ~/.local/bin and ~/.local/share/cpb..."
	@mkdir -p ~/.local/bin ~/.local/share/cpb
	@cp $(TARGET) ~/.local/bin/cpb
	@chmod +x ~/.local/bin/cpb
	@rm -rf ~/.local/share/cpb/rcre ~/.local/share/cpb/templates ~/.local/share/cpb/test-frameworks
	@cp -r assets/rcre assets/templates assets/test-frameworks ~/.local/share/cpb/
	@echo "✓ CPB installed to ~/.local/bin/cpb"
	@echo "  Ensure ~/.local/bin is in your PATH."

install: $(TARGET)
	@echo "Installing CPB v2.0 system-wide to /usr/local..."
	@sudo mkdir -p /usr/local/bin /usr/local/share/cpb
	@sudo cp $(TARGET) /usr/local/bin/cpb
	@sudo chmod +x /usr/local/bin/cpb
	@sudo rm -rf /usr/local/share/cpb/rcre /usr/local/share/cpb/templates /usr/local/share/cpb/test-frameworks
	@sudo cp -r assets/rcre assets/templates assets/test-frameworks /usr/local/share/cpb/
	@echo "✓ CPB installed to /usr/local/bin/cpb"

uninstall-user:
	@rm -f ~/.local/bin/cpb
	@rm -rf ~/.local/share/cpb
	@echo "✓ Uninstalled CPB from user directory."

uninstall:
	@sudo rm -f /usr/local/bin/cpb
	@sudo rm -rf /usr/local/share/cpb
	@echo "✓ Uninstalled CPB from system directory."

run: $(TARGET)
	@./$(TARGET) help

clean:
	@rm -rf $(BUILDDIR)

help:
	@echo "C Project Builder (CPB) v2.0 — Available Make Commands"
	@echo ""
	@echo "Build & Run:"
	@echo "  make                 Show this help message (default)"
	@echo "  make all             Build build/cpb (ISO C23, RCRE-powered)"
	@echo "  make run             Build and display 'cpb help'"
	@echo "  make clean           Remove build artifacts"
	@echo ""
	@echo "Testing & Sync:"
	@echo "  make test            Run ASan/UBSan unit tests + full E2E template matrix"
	@echo "  make test-unit       Run CPB C unit tests under ASan/UBSan"
	@echo "  make test-e2e        Run E2E project creation, compile, test & update checks"
	@echo "  make sync-rcre       Re-amalgamate core/cv/ds/full profiles from ../rcre"
	@echo ""
	@echo "Installation:"
	@echo "  make install-user    Install binary & assets to ~/.local (no sudo)"
	@echo "  make uninstall-user  Remove user installation from ~/.local"
	@echo "  make install         Install binary & assets to /usr/local (sudo)"
	@echo "  make uninstall       Remove system installation from /usr/local"
	@echo "  make help            Show this help message"

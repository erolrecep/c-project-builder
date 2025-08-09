# Makefile for C Project Builder (CPB)
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude
SRCDIR = src
INCDIR = include
BUILDDIR = build
TARGET = $(BUILDDIR)/cpb

# Find all source files
SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(BUILDDIR)/%.o)

.PHONY: all clean install install-user uninstall uninstall-user test help

all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BUILDDIR)
	$(CC) $(OBJECTS) -o $@

$(BUILDDIR)/%.o: $(SRCDIR)/%.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

clean:
	rm -rf $(BUILDDIR)

# Install CPB to system (requires sudo)
install: $(TARGET)
	@echo "Installing CPB to /usr/local/bin..."
	sudo cp $(TARGET) /usr/local/bin/cpb
	sudo chmod +x /usr/local/bin/cpb
	# Install shared data with proper subdirectories
	sudo mkdir -p /usr/local/share/cpb/src
	sudo mkdir -p /usr/local/share/cpb/include
	sudo mkdir -p /usr/local/share/cpb/test
	sudo cp -r test/test-framework /usr/local/share/cpb/
	sudo cp -r include/stb_*.h /usr/local/share/cpb/include/ 2>/dev/null || true
	sudo cp -r src/image.c src/matrix.c /usr/local/share/cpb/src/ 2>/dev/null || true
	sudo cp -r include/image.h include/matrix.h /usr/local/share/cpb/include/ 2>/dev/null || true
	@echo "CPB installed successfully!"
	@echo "You can now use 'cpb' command from anywhere."

# Install CPB to user directory (no sudo required)
install-user: $(TARGET)
	@echo "Installing CPB to ~/.local/bin..."
	mkdir -p ~/.local/bin
	# Install shared data with proper subdirectories
	mkdir -p ~/.local/share/cpb/src
	mkdir -p ~/.local/share/cpb/include
	mkdir -p ~/.local/share/cpb/test
	cp $(TARGET) ~/.local/bin/cpb
	chmod +x ~/.local/bin/cpb
	cp -r test/test-framework ~/.local/share/cpb/
	cp include/stb_*.h ~/.local/share/cpb/include/ 2>/dev/null || true
	cp src/image.c src/matrix.c ~/.local/share/cpb/src/ 2>/dev/null || true
	cp include/image.h include/matrix.h ~/.local/share/cpb/include/ 2>/dev/null || true
	@echo "CPB installed successfully to user directory!"
	@echo "Make sure ~/.local/bin is in your PATH:"
	@echo "  echo 'export PATH=\"\$$HOME/.local/bin:\$$PATH\"' >> ~/.bashrc"
	@echo "  source ~/.bashrc"
	@echo "You can now use 'cpb' command from anywhere."

# Uninstall CPB from system (requires sudo)
uninstall:
	@echo "Uninstalling CPB from system..."
	sudo rm -f /usr/local/bin/cpb
	sudo rm -rf /usr/local/share/cpb
	@echo "CPB uninstalled successfully!"

# Uninstall CPB from user directory
uninstall-user:
	@echo "Uninstalling CPB from user directory..."
	rm -f ~/.local/bin/cpb
	rm -rf ~/.local/share/cpb
	@echo "CPB uninstalled successfully!"

# Test CPB functionality
test: $(TARGET)
	@echo "Testing CPB functionality..."
	@echo "Creating test project..."
	./$(TARGET) create TestProject --template=basic
	@echo "Testing project creation completed."
	@echo "Cleaning up test project..."
	rm -rf TestProject
	@echo "Test completed successfully!"

# Run CPB with help
run: $(TARGET)
	./$(TARGET) help

# Development target - build and test
dev: clean all test
	@echo "Development build and test completed!"

# Show help information
help:
	@echo "C Project Builder (CPB) - Makefile Help"
	@echo ""
	@echo "Available targets:"
	@echo "  all           - Build CPB (default target)"
	@echo "  clean         - Remove build directory"
	@echo "  test          - Build and test CPB functionality"
	@echo "  run           - Build and show CPB help"
	@echo "  dev           - Clean, build, and test (development workflow)"
	@echo ""
	@echo "Installation targets:"
	@echo "  install       - Install CPB system-wide (requires sudo)"
	@echo "                  Installs to: /usr/local/bin/cpb"
	@echo "                  Data files: /usr/local/share/cpb/"
	@echo "  install-user  - Install CPB to user directory (no sudo required)"
	@echo "                  Installs to: ~/.local/bin/cpb"
	@echo "                  Data files: ~/.local/share/cpb/"
	@echo "                  Note: Make sure ~/.local/bin is in your PATH"
	@echo ""
	@echo "Uninstallation targets:"
	@echo "  uninstall     - Remove system-wide installation (requires sudo)"
	@echo "  uninstall-user- Remove user installation"
	@echo ""
	@echo "Recommended installation (no sudo required):"
	@echo "  make install-user"

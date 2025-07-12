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

.PHONY: all clean install uninstall test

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
	@echo "CPB installed successfully!"
	@echo "You can now use 'cpb' command from anywhere."

# Uninstall CPB from system (requires sudo)
uninstall:
	@echo "Uninstalling CPB..."
	sudo rm -f /usr/local/bin/cpb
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

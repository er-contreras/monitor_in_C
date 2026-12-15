# monitor_in_c -- build configuration
#
# Targets:
#   all       build the binary (default)
#   debug     build with -O0 -g3
#   release   build with -O3 -DNDEBUG
#   test      build and run the unit tests
#   run       build and run the monitor
#   install   install to $(PREFIX)/bin (default /usr/local)
#   uninstall remove the installed binary
#   clean     remove build artifacts

PROJECT  := outpost
VERSION  := 0.1.0

CC       ?= cc
PREFIX   ?= /usr/local
DESTDIR  ?=

BUILD    := build
SRC_DIR  := src
INC_DIR  := include
TEST_DIR := tests

# Flags that must always be applied (not overridable from the command line).
BASE_FLAGS := -std=c11 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
              -Wall -Wextra -Wpedantic

CPPFLAGS   := -I$(INC_DIR) -DPROJECT_VERSION=\"$(VERSION)\"
CFLAGS     ?= -O2 -g
ALL_CFLAGS := $(BASE_FLAGS) $(CFLAGS) $(EXTRA_CFLAGS)
LDFLAGS    ?=
LDLIBS     :=

SOURCES  := $(wildcard $(SRC_DIR)/*.c)
OBJECTS  := $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(SOURCES))
DEPS     := $(OBJECTS:.o=.d)

BIN      := $(BUILD)/$(PROJECT)
TEST_BIN := $(BUILD)/test_monitor

.PHONY: all debug release test run install uninstall clean help

all: $(BIN)

$(BIN): $(OBJECTS)
	$(CC) $(ALL_CFLAGS) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(ALL_CFLAGS) -MMD -MP -c $< -o $@

$(TEST_BIN): $(TEST_DIR)/test_monitor.c $(SRC_DIR)/monitor.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(ALL_CFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD):
	mkdir -p $@

debug:
	$(MAKE) all CFLAGS="-O0 -g3"

release:
	$(MAKE) all CFLAGS="-O3 -DNDEBUG"

test: $(TEST_BIN)
	@./$(TEST_BIN)

run: $(BIN)
	./$(BIN)

install: $(BIN)
	install -D -m 755 $(BIN) $(DESTDIR)$(PREFIX)/bin/$(PROJECT)

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/$(PROJECT)

clean:
	rm -rf $(BUILD)

help:
	@echo "Targets: all debug release test run install uninstall clean"

-include $(DEPS)
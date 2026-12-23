CC      := gcc
WINDRES := windres

CFLAGS  := -std=c11 -Wall -Wextra -Werror -O2 -DUNICODE -D_UNICODE -Isrc
LDFLAGS := -municode -mwindows -s
LIBS    := -lwtsapi32 -lshell32 -luser32 -ladvapi32

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/KeepScreen.exe
LIB       := $(BUILD_DIR)/libkeepscreen.a
RES       := $(BUILD_DIR)/app.res

# Library sources: everything except the standalone entry point.
LIB_SRCS := src/keepscreen.c src/autostart.c src/keepalive.c src/tray.c src/status_wnd.c
LIB_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(LIB_SRCS))

.PHONY: all lib clean

all: $(TARGET)
lib: $(LIB)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/winmain.o: src/winmain.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(RES): res/app.rc res/icon.ico res/app.manifest src/resource.h | $(BUILD_DIR)
	$(WINDRES) $< -O coff -o $@

$(LIB): $(LIB_OBJS)
	ar rcs $@ $^

$(TARGET): $(BUILD_DIR)/winmain.o $(LIB_OBJS) $(RES)
	$(CC) $(BUILD_DIR)/winmain.o $(LIB_OBJS) $(RES) $(LDFLAGS) $(LIBS) -o $@

clean:
	rm -rf $(BUILD_DIR)

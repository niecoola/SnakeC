CC       = gcc
CFLAGS   = -std=c11 -g -Wall -Wextra -Wpedantic $(shell pkg-config --cflags sdl3)
LDLIBS   = $(shell pkg-config --libs sdl3)
TARGET   = snake
SOURCE   = snake.c
SANFLAGS = -fsanitize=address -fno-omit-frame-pointer

.PHONY: all clean audit

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(TARGET)-asan: $(SOURCE)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ $< $(LDLIBS)

audit: $(TARGET)-asan
	ASAN_OPTIONS=fast_unwind_on_malloc=0:malloc_context_size=50 \
	LSAN_OPTIONS=suppressions=lsan.supp ./$(TARGET)-asan

clean:
	rm -f $(TARGET) $(TARGET)-asan

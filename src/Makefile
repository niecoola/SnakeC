CC = gcc
CFLAGS = -std=c11 -g -Wall -Wextra -Wpedantic $(shell pkg-config --cflags sdl3)
LDLIBS = $(shell pkg-config --libs sdl3)
SOURCE = snake.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f $(TARGET)

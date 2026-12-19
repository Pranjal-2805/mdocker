
CC = gcc

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g -O2

TARGET = build/mdocker
SOURCE = src/main.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	mkdir -p build
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean

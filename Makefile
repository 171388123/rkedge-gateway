CC := gcc
CFLAGS := -Wall -Wextra -O2

TARGET := build/rkedge
SRC := app/main.c

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC) | build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

build:
	mkdir -p build

run: all
	./$(TARGET) status

clean:
	rm -f $(TARGET)

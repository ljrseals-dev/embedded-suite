CC = gcc
CFLAGS = -Wall -Wextra -g -std=c11

TARGET = firmware_sim
SRCS = firmware/main.c firmware/hw_hal.c firmware/vfs.c

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -Icommon -Ifirmware -o $(TARGET) $(SRCS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

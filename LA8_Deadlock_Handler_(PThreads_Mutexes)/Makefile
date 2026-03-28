CC      = gcc
CFLAGS  = -Wall -Wextra -g -O2
LDFLAGS = -lpthread

TARGET  = executable
SRC     = manager.c

M ?= 10
N ?= 16
R ?= 25

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

run: $(TARGET)
	./$(TARGET) $(M) $(N) $(R)

clean:
	rm -f $(TARGET)
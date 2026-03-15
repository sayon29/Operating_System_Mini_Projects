# Compiler and flags
CC = gcc
CFLAGS = -Wall -g
LIBS = -pthread

# Targets and objects
TARGET = manufacture
OBJS = foobar.o manager.o work.o
GEN = genschedule

# Variables
# For make run: Number of foocars (f) and barcars (b)
f ?= 2
b ?= 1

# For make schedule: Parts (N) and Workers (M)
N1 ?= 16
N2 ?= 20
M1 ?= 5
M2 ?= 8
FOO_FILE = fooschedule.txt
BAR_FILE = barschedule.txt

# TARGETS

compile: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

foobar.o: foobar.c global.h
	$(CC) $(CFLAGS) -c foobar.c

manager.o: manager.c global.h
	$(CC) $(CFLAGS) -c manager.c

work.o: work.c global.h
	$(CC) $(CFLAGS) -c work.c

# Generate barschedule.txt and fooschedule.txt using make schedule
schedule: $(GEN)
	./$(GEN) $(N1) $(N2) $(M1) $(M2) $(FOO_FILE) $(BAR_FILE)

$(GEN): genschedule.c
	$(CC) $(CFLAGS) -o $(GEN) genschedule.c

# Command to run simulation using make run
run: $(TARGET)
	./$(TARGET) $(f) $(b) $(FOO_FILE) $(BAR_FILE)

# Clean to remove executables and object files and cleanall to also remove generated schedule files
clean:
	rm -f $(TARGET) $(OBJS) $(GEN)

cleanall: clean
	rm -f $(FOO_FILE) $(BAR_FILE)
CC = gcc
CFLAGS = 
LIBS = 

TARGETS = manager launcher timer process genbursts

all: $(TARGETS)

manager: manager.c common.h
	$(CC) $(CFLAGS) manager.c -o manager $(LIBS)

launcher: launcher.c common.h
	$(CC) $(CFLAGS) launcher.c -o launcher $(LIBS)

timer: timer.c common.h
	$(CC) $(CFLAGS) timer.c -o timer $(LIBS)

process: process.c common.h
	$(CC) $(CFLAGS) process.c -o process $(LIBS)

genbursts: genbursts.c
	$(CC) $(CFLAGS) genbursts.c -o genbursts $(LIBS)

run_genb: genbursts
	./genbursts

run: all
	./manager & 
	sleep 0.5s
	./timer &
	sleep 0.5s
	./launcher

clean:
	rm -f $(TARGETS)
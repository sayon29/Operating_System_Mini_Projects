CC = gcc
CFLAGS = 
LIBS = 

TARGETS = demon nomad manager 

all: $(TARGETS)

manager: manager.c cond.c
	$(CC) $(CFLAGS) manager.c -o manager $(LIBS)

nomad: nomad.c cond.c
	$(CC) $(CFLAGS) nomad.c -o nomad $(LIBS)

demon: demon.c cond.c
	$(CC) $(CFLAGS) demon.c -o demon $(LIBS)

clean:
	rm -f $(TARGETS)
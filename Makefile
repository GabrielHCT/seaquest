
CC = C:/msys64/ucrt64/bin/gcc.exe

PKGS = allegro-5 allegro_font-5 allegro_ttf-5 allegro_primitives-5 allegro_image-5

CFLAGS = -Wall -g $(shell pkg-config --cflags $(PKGS))
LDLIBS = $(shell pkg-config --libs $(PKGS))

all: seaquest_v0.exe

seaquest_v0.exe: seaquest_v0.o
	$(CC) -o $@ $^ $(LDLIBS)

seaquest_v0.o: seaquest_v0.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	del /Q seaquest_v0.o seaquest_v0.exe 2>NUL

CC = gcc
FLAGS = -O0 -g -DU4
.PHONY: all static
all: build/main.i build/main.s build/main.o build/sub.o build/main_sub build/sub_main

build/main.i: main.c Makefile
	mkdir -p build
	$(CC) -DU4 -E main.c -o $@

build/main.s: main.c Makefile
	mkdir -p build
	$(CC) -O0 -DU4 -S -fverbose-asm main.c -o $@

build/main.o: main.c Makefile
	mkdir -p build
	$(CC) $(FLAGS) -c main.c -o $@

build/sub.o: sub.c Makefile
	mkdir -p build
	$(CC) $(FLAGS) -c sub.c -o $@

build/main_sub: main.c sub.c Makefile
	mkdir -p build
	$(CC) $(FLAGS) main.c sub.c -o $@

build/sub_main: main.c sub.c Makefile
	mkdir -p build
	$(CC) $(FLAGS) sub.c main.c -o $@

static: build/main_static
build/main_static: main.c sub.c Makefile
	mkdir -p build
	$(CC) $(FLAGS) -static main.c sub.c -o $@

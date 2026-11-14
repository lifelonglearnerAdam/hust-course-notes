CC = gcc
WARN = -Wall -Wextra
SOURCES = storage.c bitops.c main.c

.PHONY: all debug release run check
all: debug
debug: build/Debug/lab1
release: build/Release/lab1

build/Debug/lab1: $(SOURCES) lab.h Makefile
	mkdir -p $(@D)
	$(CC) -std=c11 $(WARN) -O0 -g $(SOURCES) -o $@

build/Release/lab1: $(SOURCES) lab.h Makefile
	mkdir -p $(@D)
	$(CC) -std=c11 $(WARN) -O2 -g0 $(SOURCES) -o $@

run: debug
	./build/Debug/lab1

check: debug release
	./build/Debug/lab1 --check
	./build/Release/lab1 --check

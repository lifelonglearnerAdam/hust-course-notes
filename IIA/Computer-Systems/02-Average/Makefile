CC = gcc
WARN = -Wall -Wextra
SOURCES = grades.c average.s main.c sort_variants.c

.PHONY: all debug release run check
all: debug
debug: build/Debug/lab2
release: build/Release/lab2

build/Debug/lab2: $(SOURCES) grades.h Makefile
	mkdir -p $(@D)
	$(CC) -std=c11 $(WARN) -O0 -g $(SOURCES) -o $@

build/Release/lab2: $(SOURCES) grades.h Makefile
	mkdir -p $(@D)
	$(CC) -std=c11 $(WARN) -O2 -g0 $(SOURCES) -o $@

run: debug
	./build/Debug/lab2

check: debug release
	./build/Debug/lab2 --check
	./build/Release/lab2 --check

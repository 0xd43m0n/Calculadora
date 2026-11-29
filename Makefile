CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -Wpedantic -std=c11 -O2
GTK     := $(shell pkg-config --cflags --libs gtk+-3.0 2>/dev/null)

all: calc

calc: src/main.c src/calc_core.c src/calc_core.h
	$(CC) $(CFLAGS) src/main.c src/calc_core.c -o $@ $(GTK) -lm

test_calc: tests/test_calc.c src/calc_core.c src/calc_core.h
	$(CC) $(CFLAGS) -fsanitize=address,undefined tests/test_calc.c src/calc_core.c -o $@ -lm

test: test_calc
	./test_calc

clean:
	rm -f calc test_calc

.PHONY: all test clean

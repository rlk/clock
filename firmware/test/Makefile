
SRC= ../astro.c ../calc.c ../const.c ../print.c ../work.c ../set.c ../unit.c tests.c
INC= ..

.PHONY: plot diff

tests : $(SRC) ../astro.h ../print.h
	cc -g -o tests $(SRC) -I$(INC)

test : run

run : tests
	./tests

diff : tests
	./tests | git --no-pager diff --no-index --word-diff=color --word-diff-regex=[0-9]* solstice-equinox-1991-2000.txt - || true

plot : tests
	./tests -p | ./plot.py

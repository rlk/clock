
SRC= ../astro.c ../const.c ../print.c ../state.c ../event.c tests.c
INC= ..

tests : $(SRC)
	cc -g -o tests $^ -I$(INC)

test : diff

run : tests
	./tests

diff : tests
	./tests | git --no-pager diff --no-index --word-diff=color --word-diff-regex=[0-9]* solstice-equinox-1991-2000.txt - || true

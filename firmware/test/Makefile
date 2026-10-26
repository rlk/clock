
SRC= ../astro.c ../const.c ../state.c ../event.c test.c
INC= ..

bin : $(SRC)
	cc -g -o bin $^ -I$(INC)

run : bin
	./bin

diff : bin
	./bin | git --no-pager diff --no-index --word-diff=color --word-diff-regex=[0-9]* solstice-equinox-1991-2000.txt - || true

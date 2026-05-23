# Examine me if you wish, but we will learn about Makefiles in a later
# lecture.  This file allows us to automate tedious repetitive build
# commands
CFLAGS = -Wall -Werror -D _GNU_SOURCE 
GCC = gcc $(CFLAGS)

all: exec fork race threadtest threadtestInt

exec: exec.c
	$(GCC) exec.c -o exec

race: race.c
	$(GCC) -pthread race.c -o race

threadtest: threadtest.c
	$(GCC) -pthread threadtest.c -o threadtest

threadtestInt: threadtestInt.c
	$(GCC) -pthread threadtestInt.c -o threadtestInt

fork: fork.c
	$(GCC) $< -o $@


clean:
	rm -f exec fork race threadtest threadtestInt

CC=gcc
CFLAGS=-Wall -Wextra -g -std=c11

all: implicit explicit

# build target 'implicit'
implicit: memory_driver.o implicit_allocator.o utils.o
	$(CC) $(CFLAGS) -o implicit memory_driver.o implicit_allocator.o utils.o

# build target 'explicit'
explicit: memory_driver.o explicit_allocator.o utils.o
	$(CC) $(CFLAGS) -o explicit memory_driver.o explicit_allocator.o utils.o

memory_driver.o: memory_driver.c allocator.h
	$(CC) $(CFLAGS) -c memory_driver.c

implicit_allocator.o: implicit_allocator.c allocator.h utils.h
	$(CC) $(CFLAGS) -c implicit_allocator.c

explicit_allocator.o: explicit_allocator.c allocator.h utils.h
	$(CC) $(CFLAGS) -c explicit_allocator.c

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c

clean:
	rm -f *.o implicit explicit

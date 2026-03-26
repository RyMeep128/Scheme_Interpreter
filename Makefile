.PHONY: clean memtest-linkedlist memtest-talloc

CC = clang
CFLAGS = -g -Wall -Wextra -Wpedantic

HDRS = linkedlist.h value.h talloc.h

COMMON_OBJS = linkedlist.o talloc.o

talloc_test: talloc_test.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

linkedlist_test: linkedlist_test.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

memtest-talloc: talloc_test
	valgrind --leak-check=full --show-leak-kinds=all ./talloc_test

memtest-linkedlist: linkedlist_test
	valgrind --leak-check=full --show-leak-kinds=all ./linkedlist_test

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o linkedlist talloc_test linkedlist_test
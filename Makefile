.PHONY: clean memtest-linkedlist memtest-talloc memtest-tokenizer

CC = clang
CFLAGS = -g -Wall -Wextra -Wpedantic -std=c11 -ggdb -O2

HDRS = linkedlist.h value.h talloc.h tokenizer.h vector.h interpreter.h primitive_functions.h

COMMON_OBJS = linkedlist.c talloc.c vector.c parser.c interpreter.c primitive_functions.c

tokenizer: main_tokenize.o tokenizer.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

parser: main_parse.o tokenizer.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

interpreter: main.c tokenizer.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) -lc -lm $^ -o $@

memtest-tokenizer: tokenizer
	valgrind --leak-check=full --show-leak-kinds=all ./tokenizer

talloc_test: talloc_test.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

linkedlist_test: linkedlist_test.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

memtest-talloc: talloc_test
	valgrind --leak-check=full --show-leak-kinds=all ./talloc_test

memtest-linkedlist: linkedlist_test
	valgrind --leak-check=full --show-leak-kinds=all ./linkedlist_test

memtest-interpreter: interpreter
	valgrind --leak-check=full --show-leak-kinds=all ./interpreter < input.scm


%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o tokenizer talloc_test linkedlist_test parser interpreter

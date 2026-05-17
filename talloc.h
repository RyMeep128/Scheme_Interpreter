#include "interpreter.h"
#include <stdlib.h>

#ifndef TALLOC_H
#define TALLOC_H

/*
 * Allocates memory of the requested size and tracks the resulting pointer
 * in the active list.
 * @param size  Number of bytes to allocate.
 * @returns A pointer to the newly allocated memory block.
 * @exception Undefined behavior if assertions are disabled and malloc fails.
 */
void *talloc(size_t size);

void mark(Frame *top);
void sweep(void);
void markChildren(Value *val);

/*
 * Frees all memory blocks allocated by talloc, along with all nodes used
 * to maintain the active list.
 * @param None.
 * @returns No return value.
 * @exception Safe to call after initialization; behavior depends on the
 * integrity of the active list.
 */
void tfree(void);

void tfreeptr(void *ptr);

/*
 * Frees all tracked allocations and then terminates the program with the
 * provided exit status.
 * @param status  Integer status code passed to exit.
 * @returns No return value.
 * @exception This function does not return.
 */
void texit(int status);

#endif

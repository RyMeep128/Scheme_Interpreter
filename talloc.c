#include "talloc.h"
#include "interpreter.h"
#include "linkedlist.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct ActiveNode {
    bool marker;
    void *memory;
    struct ActiveNode *next;
};

typedef struct ActiveNode ActiveNode;

static char init = false; // If 0 then garbage data is in headNode
static ActiveNode *headNode;

ActiveNode *cdr_activenode(ActiveNode *node);
ActiveNode *cons_activenode(ActiveNode *first, ActiveNode *second);

void markVal(Value *val) {
    bool *valueMarker = (bool *)val - 1;
    *valueMarker = true;
}

void markFrame(Frame *val) {
    bool *valueMarker = (bool *)val - 1;
    *valueMarker = true;
}

void markChildren(Value *val) {
    markVal(val);
    if (val->type == CONS_TYPE) {
        markChildren(car(val));
        markChildren(cdr(val));
    }

    if (val->type == CLOSURE_TYPE) {
        mark(val->cl.parent);
        markChildren(val->cl.body);
        markChildren(val->cl.params);
    }
}

void mark(Frame *top) {
    markFrame(top);

    Value *bindings = top->bindings;
    markChildren(bindings);
}

void sweep() {
    ActiveNode *curNode = headNode;
    ActiveNode *lastNode;

    if (curNode->next != NULL) {
        curNode = curNode->next;
    } else {
        return; // bad, you don't have anythingy yet
    }

    lastNode = headNode;
    curNode = curNode->next;

    while (curNode->next != NULL) {

        if (curNode->marker == false) {
            lastNode->next = curNode->next;
            free(curNode->memory);
            free(curNode);
            printf(".");
        } else {
            curNode->marker = false;
        }

        lastNode = curNode;
        curNode = curNode->next;
    }
}

/*
 * Allocates memory of the requested size and tracks the resulting pointer
 * in the active list.
 * @param size  Number of bytes to allocate.
 * @returns A pointer to the newly allocated memory block.
 * @exception Undefined behavior if assertions are disabled and malloc fails.
 */
void *talloc(size_t size) {
    void *result;
    ActiveNode *newNode;

    if (!init) { // Create a null node if first startup
        headNode = malloc(sizeof(ActiveNode));
        assert(headNode != NULL); // Check what we just malloc'ed
        headNode->memory = NULL;
        headNode->next = NULL;
        headNode->marker = true;
        init = true;
    }

    result = malloc(size);
    if (result == NULL) {
        printf("Out of memory.\n");
        texit(-1);
    }
    newNode = malloc(sizeof(ActiveNode));
    if (newNode == NULL) {
        printf("Out of memory.\n");
        texit(-1);
    }
    newNode->memory = result;
    newNode->marker = false;
    headNode = cons_activenode(newNode, headNode);

    return result;
}

ActiveNode *cons_activenode(ActiveNode *first, ActiveNode *second) {
    first->next = second;
    return first;
}

ActiveNode *cdr_activenode(ActiveNode *node) { return node->next; }

/*
 * Frees all memory blocks allocated by talloc, along with all nodes used
 * to maintain the active list.
 * @param None.
 * @returns No return value.
 * @exception Safe to call after initialization; behavior depends on the
 * integrity of the active list.
 */
void tfree(void) {
    ActiveNode *curNode = headNode;
    while (curNode != NULL) {
        ActiveNode *nextNode = curNode->next;
        free(curNode->memory);
        free(curNode);
        curNode = nextNode;
    }

    headNode = NULL;
    init = false;
}

/*
 * Frees specific pointer while keeping the linked list intact
 * @param ptr Pointer to memory to free.
 * @returns No return value.
 * @exception This function calls texit(-1) if fed a ptr not allocated
 * with talloc.
 */
void tfreeptr(void *ptr) {
    assert(ptr != NULL);

    ActiveNode *curNode = headNode;
    ActiveNode *lastNode;

    if (curNode->memory == ptr) {
        headNode = curNode->next;
        free(curNode->memory);
        free(curNode);
        return;
    }

    lastNode = curNode;
    curNode = curNode->next;

    while (curNode->next != NULL) {

        if (curNode->memory == ptr) {
            lastNode->next = curNode->next;
            free(curNode->memory);
            free(curNode);
            return;
        }

        lastNode = curNode;
        curNode = curNode->next;
    }

    printf("ERROR, ptr %p not found, exiting\n", ptr);
    texit(-1);
}

/*
 * Frees all tracked allocations and then terminates the program with the
 * provided exit status.
 * @param status  Integer status code passed to exit.
 * @returns No return value.
 * @exception This function does not return.
 */
void texit(int status) {
    tfree();
    exit(status);
}

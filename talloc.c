#include "talloc.h"
#include <assert.h>
#include <stdlib.h>

struct ActiveNode {
    void *memory;
    struct ActiveNode *next;
};

typedef struct ActiveNode ActiveNode;

static char init = 0; // If 0 then garbage data is in headNode
static ActiveNode *headNode;

ActiveNode *cdr_activenode(ActiveNode *node);
ActiveNode *cons_activenode(ActiveNode *first, ActiveNode *second);

/*
 * A malloc-like function that allocates memory, tracking all allocated
 * pointers in the "active list."  (You can choose your implementation of the
 * active list, but whatever it is, your talloc code should NOT call functions
 * in linkedlist.h; instead, implement any list-like behavior directly here.
 * Otherwise you'll end up with circular dependencies, since you're going to
 * modify the linked list to use talloc instead of malloc.)
 */
void *talloc(size_t size) {
    void *result;
    ActiveNode *newNode;

    if (!init) { // Create a null node if first startup
        headNode = malloc(sizeof(ActiveNode));
        assert(headNode != NULL); // Check what we just malloc'ed
        headNode->memory = NULL;
        headNode->next = NULL;
        init = 1;
    }

    result = malloc(size);
    assert(result != NULL); // Check what we just malloc'ed
    newNode = malloc(sizeof(ActiveNode));
    assert(newNode != NULL); // Check what we just malloc'ed
    newNode->memory = result;
    headNode = cons_activenode(newNode, headNode);

    return result;
}

ActiveNode *cons_activenode(ActiveNode *first, ActiveNode *second) {
    first->next = second;
    return first;
}

ActiveNode *cdr_activenode(ActiveNode *node) {
    assert(node->next != NULL);
    return node->next;
}



/*
 * Free all pointers allocated by talloc, as well as whatever memory you
 * malloc'ed to create/update the active list.
 */
void tfree() {
    ActiveNode *curNode = headNode;
    while(curNode != NULL){
        ActiveNode *nextNode = curNode->next;
        free(curNode->memory);
        free(curNode);
        curNode = nextNode;
    }

    headNode = NULL;
    init = 0;
}

/*
 * A simple two-line function to stand in for the C function "exit", which
 * calls tfree() and then exit().  (You'll use this later to allow a clean exit
 * from your interpreter when you encounter an error: so memory can be
 * automatically cleaned up when exiting.)
 */
void texit(int status) {
    tfree();
    exit(status);
}


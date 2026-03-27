#include "talloc.h"
#include <assert.h>
#include <stdlib.h>
#include <stdbool.h>

struct ActiveNode {
    void *memory;
    struct ActiveNode *next;
};

typedef struct ActiveNode ActiveNode;

static char init = false; // If 0 then garbage data is in headNode
static ActiveNode *headNode;

ActiveNode *cdr_activenode(ActiveNode *node);
ActiveNode *cons_activenode(ActiveNode *first, ActiveNode *second);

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
        init = true;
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
 * Frees all memory blocks allocated by talloc, along with all nodes used
 * to maintain the active list.
 * @param None.
 * @returns No return value.
 * @exception Safe to call after initialization; behavior depends on the integrity of the active list.
 */
void tfree(void) {
    ActiveNode *curNode = headNode;
    while(curNode != NULL){
        ActiveNode *nextNode = cdr_active(curNode);
        free(curNode->memory);
        free(curNode);
        curNode = nextNode;
    }

    headNode = NULL;
    init = false;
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


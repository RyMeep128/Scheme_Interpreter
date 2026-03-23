

#include "linkedlist.h"
#include "value.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

/*
 * Create an empty list (a new Value object of type NULL_TYPE).
 */
Value *makeNull() {
    Value *result = malloc(sizeof(Value));
    if(result == NULL) {
        printf("Memory allocation failed.\n");
        return NULL;
    }
    result->type = NULL_TYPE;
    return result;
}

/*
 * Create a nonempty list (a new Value object of type CONS_TYPE).
 */
Value *cons(Value *car, Value *cdr) {
    Value *result = malloc(sizeof(Value));
    if(result == NULL) {
        printf("Memory allocation failed.\n");
        return NULL;
    }
    result->type = CONS_TYPE;
    result->c.car = car;
    result->c.cdr = cdr;
    return result;
}

/*
 * Print a representation of the contents of a linked list.
 */
void display(Value *list){
    assert(list != NULL);
    assert(list->type == CONS_TYPE); // must be true to be a linked list

    while(list->type != NULL_TYPE) {

        Value *carOfList = list->c.car;

        switch(carOfList->type) {
            case INT_TYPE:
                printf("%d  ", carOfList->i);
                break;
            case DOUBLE_TYPE:
                printf("%f  ", carOfList->d);
                break;
            case STR_TYPE:
                printf("%s  ", carOfList->s);
                break;
            case CONS_TYPE:
                printf("This should be impossible right now :) ");
                break;
            case NULL_TYPE:
                printf("This should really be impossible");
                break;
        }

        list = list->c.cdr;

    }

    printf("\n");

}

/*
 * Get the car value of a given list.
 * (Uses assertions to ensure that this is a legitimate operation.)
 */
Value *car(Value *list) {
    assert(list != NULL);
    assert(list->type == CONS_TYPE);

    return list->c.car;
}

/*
 * Get the cdr value of a given list.
 * (Uses assertions to ensure that this is a legitimate operation.)
 */
Value *cdr(Value *list) {
    assert(list != NULL);
    assert(list->type == CONS_TYPE);

    return list->c.cdr;
}

/*
 * Test if the given value is a NULL_TYPE value.
 * (Uses assertions to ensure that this is a legitimate operation.)
 */
bool isNull(Value *value) {
    assert(value != NULL);

    return value->type == NULL_TYPE;
}

/*
 * Compute the length of the given list.
 * (Uses assertions to ensure that this is a legitimate operation.)
 */
int length(Value *value){
    assert(value != NULL);

    int length = 0;
    Value *curNode = value;
    while(curNode->type != NULL_TYPE){
        curNode = cdr(curNode);
        length++;
    }
    
    return length;
}

/*
 * Create a new linked list whose entries correspond to the given list's
 * entries, but in reverse order.  The resulting list is a deep copy of the
 * original: that is, there should be no shared memory between the original
 * list and the new one.
 *
 * (Uses assertions to ensure that this is a legitimate operation.)
 *
 * FAQ: What if there are nested lists inside that list?
 * ANS: There won't be for this assignment. There will be later, but that will
 *      be after we've got an easier way of managing memory.
 */
Value *reverse(Value *list){
    assert(list != NULL);
    assert(list->type == CONS_TYPE); // must be a valid linked list

    Value *revList = makeNull();
    while(list->type != NULL_TYPE) {
        revList = cons(car(list), revList);
        list = cdr(list);
    }

    return revList;
}

/*
 * Frees up all memory directly or indirectly referred to by list.
 *
 * (Uses assertions to ensure that this is a legitimate operation.)
 *
 * FAQ: What if there are nested lists inside that list?
 * ANS: There won't be for this assignment. There will be later, but that will
 *      be after we've got an easier way of managing memory.
*/
void cleanup(Value *list){
    assert(list != NULL);

    Value *curNode = list;
    while(curNode->type != NULL_TYPE){
        Value *prevNode = curNode;
        assert(list != NULL);
        curNode = cdr(curNode);

        //We only need special behavior on a string
        if(car(prevNode)->type == STR_TYPE){
            free(car(prevNode)->s);
        }

        free(car(prevNode));
        free(prevNode);
    }

    free(curNode);
}

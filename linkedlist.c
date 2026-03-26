

#include "linkedlist.h"
#include "value.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

/*
 * Allocates and returns an empty list node represented as a Value with type NULL_TYPE.
 * @param None.
 * @returns A pointer to a newly allocated Value initialized to NULL_TYPE, or NULL if allocation fails.
 * @exception Returns NULL and prints an error message if memory allocation fails.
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
 * Allocates and returns a new nonempty list node whose car and cdr fields are initialized
 *          to the provided Value pointers.
 * @param car  Pointer to the Value stored in the head of the new list node.
 * @param cdr  Pointer to the Value stored in the tail of the new list node.
 * @returns A pointer to a newly allocated Value initialized as CONS_TYPE, or NULL if allocation fails.
 * @exception Returns NULL and prints an error message if memory allocation fails.
 * 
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
 * Returns the head element of a nonempty list.
 * @param list  Pointer to a Value expected to be a valid CONS_TYPE list node.
 * @returns The Value pointer stored in list->c.car.
 * @exception Undefined behavior if assertions are disabled and list is invalid.
 */
Value *car(Value *list) {
    assert(list != NULL);
    assert(list->type == CONS_TYPE);

    return list->c.car;
}

/*
 * Returns the tail of a nonempty list.
 * @param list  Pointer to a Value expected to be a valid CONS_TYPE list node.
 * @returns The Value pointer stored in list->c.cdr.
 * @exception Undefined behavior if assertions are disabled and list is invalid.
 */
Value *cdr(Value *list) {
    assert(list != NULL);
    assert(list->type == CONS_TYPE);

    return list->c.cdr;
}


/*
 * Determines whether a Value represents the empty list.
 * @param value  Pointer to the Value being tested.
 * @returns true if value->type is NULL_TYPE; otherwise false.
 * @exception Undefined behavior if assertions are disabled and value is NULL.
 */
bool isNull(Value *value) {
    assert(value != NULL);

    return value->type == NULL_TYPE;
}

/*
 * Computes the number of nodes in a linked list terminated by NULL_TYPE.
 * @param value  Pointer to the first node of the list.
 * @returns The number of CONS_TYPE nodes before the terminating NULL_TYPE node.
 * @exception Undefined behavior if assertions are disabled and the list is malformed.
 */
int length(Value *value){
    assert(value != NULL);

    int length = 0;
    Value *curNode = value;
    while(curNode->type != NULL_TYPE){
        assert(curNode->type == CONS_TYPE);
        curNode = cdr(curNode);
        length++;
    }
    
    return length;
}

/*
 * Prints each element of the list to stdout in sequence, followed by a newline.
 * @param list  Pointer to the first node of the list to display.
 * @returns No return value.
 * @exception Output is limited to the handled Value types; malformed lists may trigger assertions.
 */
void display(Value *list){
    assert(list != NULL);

    while(list->type != NULL_TYPE) {
        assert(list->type == CONS_TYPE);
        Value *carOfList = car(list);
        assert(carOfList != NULL);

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
            default:
                assert(0 && "Unsupported type");
                break;
        }

        list = cdr(list);

    }

    printf("\n");

}

/*
 * Creates a deep copy of a single Value node for supported scalar types.
 * @param node  Pointer to the Value to copy.
 * @returns A newly allocated deep copy of node for INT_TYPE, DOUBLE_TYPE, or STR_TYPE.
 * @exception Aborts via assertion for unsupported types or if string duplication fails.
 */
Value *deepCopy(Value *node){
    assert(node != NULL);
    valueType type = node->type;
    Value *newNode = makeNull();
    assert(newNode != NULL);

    switch(type){
        case INT_TYPE:
            newNode->type = INT_TYPE;
            newNode->i = node->i;
            break;
        case DOUBLE_TYPE:
            newNode->type = DOUBLE_TYPE;
            newNode->d = node->d;
            break;
        case STR_TYPE:
            newNode->type = STR_TYPE;
            newNode->s = strdup(node->s);
            assert(newNode->s != NULL);
            break;
        default:
            free(newNode);
            assert(0 && "Unsupported type in deepCopy");
            break;
    }

    return newNode;
}

/*
 * Builds and returns a reversed deep copy of a linked list.
 * @param list  Pointer to the first node of the source list.
 * @returns A newly allocated list containing deep-copied elements in reverse order.
 * @exception Behavior is invalid for malformed lists; deepCopy may assert on unsupported element types.
 */
Value *reverse(Value *list){
    assert(list != NULL);

    Value *revList = makeNull();
    while(list->type != NULL_TYPE) {
        assert(list->type == CONS_TYPE);
        revList = cons(deepCopy(car(list)), revList);
        list = cdr(list);
    }

    
    return revList;
}


/*
 * Frees all memory owned by a linked list, including string payloads stored in STR_TYPE nodes.
 * @param list  Pointer to the first node of the list to deallocate.
 * @returns No return value.
 * @exception Behavior is invalid for malformed lists or shared ownership patterns not handled by this implementation.
 */
void cleanup(Value *list){
    assert(list != NULL);

    Value *curNode = list;
    while(curNode->type != NULL_TYPE){
        Value *prevNode = curNode;
        assert(curNode != NULL);
        assert(curNode->type == CONS_TYPE);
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

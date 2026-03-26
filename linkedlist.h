#include <stdbool.h>
#include "value.h"

#ifndef LINKEDLIST_H
#define LINKEDLIST_H

/*
 * Allocates and returns an empty list node represented as a Value with type NULL_TYPE.
 * @param None.
 * @returns A pointer to a newly allocated Value initialized to NULL_TYPE, or NULL if allocation fails.
 * @exception Returns NULL and prints an error message if memory allocation fails.
 *
 */
Value *makeNull();

/*
 * Allocates and returns a new nonempty list node whose car and cdr fields are initialized
 *          to the provided Value pointers.
 * @param car  Pointer to the Value stored in the head of the new list node.
 * @param cdr  Pointer to the Value stored in the tail of the new list node.
 * @returns A pointer to a newly allocated Value initialized as CONS_TYPE, or NULL if allocation fails.
 * @exception Returns NULL and prints an error message if memory allocation fails.
 */
Value *cons(Value *car, Value *cdr);

/*
 * Prints each element of the list to stdout in sequence, followed by a newline.
 * @param list  Pointer to the first node of the list to display.
 * @returns No return value.
 * @exception Output is limited to the handled Value types; malformed lists may trigger assertions.
 */
void display(Value *list);

/*
 * Returns the head element of a nonempty list.
 * @param list  Pointer to a Value expected to be a valid CONS_TYPE list node.
 * @returns The Value pointer stored in list->c.car.
 * @exception Undefined behavior if assertions are disabled and list is invalid.
 */
Value *car(Value *list);

/*
 * Returns the tail of a nonempty list.
 * @param list  Pointer to a Value expected to be a valid CONS_TYPE list node.
 * @returns The Value pointer stored in list->c.cdr.
 * @exception Undefined behavior if assertions are disabled and list is invalid.
 */
Value *cdr(Value *list);

/*
 * Determines whether a Value represents the empty list.
 * @param value  Pointer to the Value being tested.
 * @returns true if value->type is NULL_TYPE; otherwise false.
 * @exception Undefined behavior if assertions are disabled and value is NULL.
 */
bool isNull(Value *value);

/*
 * Computes the number of nodes in a linked list terminated by NULL_TYPE.
 * @param value  Pointer to the first node of the list.
 * @returns The number of CONS_TYPE nodes before the terminating NULL_TYPE node.
 * @exception Undefined behavior if assertions are disabled and the list is malformed.
 */
int length(Value *value);

/*
 * Builds and returns a reversed deep copy of a linked list.
 * @param list  Pointer to the first node of the source list.
 * @returns A newly allocated list containing deep-copied elements in reverse order.
 * @exception Behavior is invalid for malformed lists; deep copying supports only the implemented scalar element types.
 */
Value *reverse(Value *list);

/*
 * Frees all memory owned by a linked list, including string payloads stored in STR_TYPE nodes.
 * @param list  Pointer to the first node of the list to deallocate.
 * @returns No return value.
 * @exception Behavior is invalid for malformed lists or shared ownership patterns not handled by this implementation.
 */
void cleanup(Value *list);

#endif
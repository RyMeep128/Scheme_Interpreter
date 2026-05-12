#include "linkedlist.h"
#include "primitive_functions.h"
#include "talloc.h"
#include "value.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Value *voidValue(void) {
    Value *result = talloc(sizeof(Value));
    result->type = VOID_TYPE;
    return result;
}

Value *makeBool(bool b) {
    Value *v = talloc(sizeof(Value));
    v->type = BOOL_TYPE;
    v->b = b;
    return v;
}

Value *makeInt(int i) {
    Value *v = talloc(sizeof(Value));
    v->type = INT_TYPE;
    v->i = i;
    return v;
}

Value *makeString(char *s) {
    Value *v = talloc(sizeof(Value));
    v->type = STR_TYPE;
    v->s = s;
    return v;
}

/*
 * Allocates and returns an empty list node represented as a Value with type
 * NULL_TYPE.
 * @param None.
 * @returns A pointer to a newly allocated Value initialized to NULL_TYPE, or
 * NULL if allocation fails.
 * @exception Returns NULL and prints an error message if memory allocation
 * fails.
 */
Value *makeNull(void) {
    Value *result = talloc(sizeof(Value));
    result->type = NULL_TYPE;
    return result;
}

/*
 * Allocates and returns a new nonempty list node whose car and cdr fields are
 * initialized to the provided Value pointers.
 * @param car  Pointer to the Value stored in the head of the new list node.
 * @param cdr  Pointer to the Value stored in the tail of the new list node.
 * @returns A pointer to a newly allocated Value initialized as CONS_TYPE, or
 * NULL if allocation fails.
 * @exception Returns NULL and prints an error message if memory allocation
 * fails.
 *
 */
Value *cons(Value *car, Value *cdr) {
    Value *result = talloc(sizeof(Value));
    result->type = CONS_TYPE;
    result->c.car = car;
    result->c.cdr = cdr;
    return result;
}

/*
 * Returns the head element of a nonempty list.
 * @param list  Pointer to a Value expected to be a valid CONS_TYPE list node.
 * @returns The Value pointer stored in list->c.car.
 * @exception Undefined behavior if assertions are disabled and list is
 * invalid.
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
 * @exception Undefined behavior if assertions are disabled and list is
 * invalid.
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
 * @returns The number of CONS_TYPE nodes before the terminating NULL_TYPE
 * node.
 * @exception Undefined behavior if assertions are disabled and the list is
 * malformed.
 */
int length(Value *value) {
    assert(value != NULL);

    int length = 0;
    Value *curNode = value;
    while (!isNull(curNode)) {
        if (curNode->type == CONS_TYPE) {
            curNode = cdr(curNode);
            length++;
        } else {
            length++;
            break;
        }
    }

    return length;
}

void printSingle(Value *arg) {
    assert(arg != NULL);

    switch (arg->type) {
    case INT_TYPE:
        printf("%d", arg->i);
        break;
    case DOUBLE_TYPE:
        printf("%f", arg->d);
        break;
    case STR_TYPE:
        printf("\"%s\"", arg->s);
        break;
    case SYMBOL_TYPE:
        printf("%s", arg->s);
        break;
    case BOOL_TYPE:
        if (arg->b) {
            printf("#t");
        } else {
            printf("#f");
        }
        break;
    case NULL_TYPE:
        printf("(");
        printf(")");
        break;
    case CLOSURE_TYPE:
        printf("#<procedure>");
        break;
    case VARIADIC_LAMBDA_TYPE:
        printf("#<procedure>");
        break;
    case VOID_TYPE:
        break;
    case PRIMITIVE_TYPE:
        printf("#<primitive>");
        break;
    default:
        assert(0 && "Unsupported type for print single");
        break;
    }
}
void displayRec(Value *list) {
    assert(list != NULL);
    assert(list->type == CONS_TYPE && "displayRec requires CONS_TYPE");

    // IF car(list) is cons we will end up here again recursively
    display(car(list));

    list = cdr(list);

    if (list->type == NULL_TYPE) { // Proper List End
        return;
    } else if (list->type == CONS_TYPE) { // Continue Case
        printf(" ");
        displayRec(list);
        return;
    } else { // Improper ending, not NULL_TYPE but no continue
        printf(" . ");
        printSingle(list);
        return;
    }
}

/*
 * Prints each element of the list to stdout in sequence, followed by a
 * newline.
 * @param list  Pointer to the first node of the list to display.
 * @returns No return value.
 * @exception Output is limited to the handled Value types; malformed lists
 * may trigger assertions.
 */
void display(Value *list) {
    assert(list != NULL);

    switch (list->type) {
    case CONS_TYPE:
        printf("(");
        displayRec(list);
        printf(")");
        break;
    default:
        printSingle(list);
        return;
    }
}

void printType(Value *type) {
    switch (type->type) {
    case PTR_TYPE:
        printf("Pointer Type\n");
        break;
    case INT_TYPE:
        printf("Int Type\n");
        break;
    case DOUBLE_TYPE:
        printf("Double Type\n");
        break;
    case STR_TYPE:
        printf("String Type\n");
        break;
    case CONS_TYPE:
        printf("Cons Type\n");
        break;
    case NULL_TYPE:
        printf("Null Type\n");
        break;
    case OPEN_TYPE:
        printf("Open Type\n");
        break;
    case CLOSE_TYPE:
        printf("Close Type\n");
        break;
    case BOOL_TYPE:
        printf("Bool Type\n");
        break;
    case SYMBOL_TYPE:
        printf("Symbol Type\n");
        break;
    case VOID_TYPE:
        printf("Void Type\n");
        break;
    case CLOSURE_TYPE:
        printf("Closure Type\n");
        break;
    case PRIMITIVE_TYPE:
        printf("Primitive Type\n");
        break;
    case VARIADIC_LAMBDA_TYPE:
        printf("VARIADIC_LAMBDA_TYPE\n");
        break;
    default:
        printf("Unknown type, ask Ryan why, %d", type->type);
        break;
    }
}

/*
 * Builds and returns a reversed shallow copy of a linked list.
 * @param list  Pointer to the first node of the source list.
 * @returns A newly allocated list containing shallow-copied elements in
 * reverse order.
 * @exception Behavior is invalid for malformed lists
 */
Value *reverse(Value *list) {
    assert(list != NULL);

    Value *revList = makeNull();

    while (!isNull(list)) {
        assert(list->type == CONS_TYPE);
        revList = cons(car(list), revList);
        list = cdr(list);
    }

    return revList;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "value.h"
#include "linkedlist.h"

static Value *makeInt(int x) {
    Value *v = malloc(sizeof(Value));
    v->type = INT_TYPE;
    v->i = x;
    return v;
}

static Value *makeDouble(double x) {
    Value *v = malloc(sizeof(Value));
    v->type = DOUBLE_TYPE;
    v->d = x;
    return v;
}

static Value *makeString(const char *s) {
    Value *v = malloc(sizeof(Value));
    v->type = STR_TYPE;
    v->s = malloc(strlen(s) + 1);
    strcpy(v->s, s);
    return v;
}

static void testEmptyList(void) {
    printf("------ testEmptyList ------\n");

    Value *empty = makeNull();

    printf("isNull(empty) = %d\n", isNull(empty));
    printf("length(empty) = %d\n", length(empty));

    printf("display(empty):\n");
    display(empty);

    printf("reverse(empty):\n");
    Value *revEmpty = reverse(empty);
    display(revEmpty);
    printf("length(reverse(empty)) = %d\n", length(revEmpty));
    printf("isNull(reverse(empty)) = %d\n", isNull(revEmpty));

    cleanup(revEmpty);
    cleanup(empty);

    printf("\n");
}

static void testSingleElementList(void) {
    printf("------test Single Element List ------\n");

    Value *list = makeNull();
    list = cons(makeInt(42), list);

    printf("display(list):\n");
    display(list);
    printf("length(list) = %d\n", length(list));
    printf("isNull(list) = %d\n", isNull(list));

    Value *rev = reverse(list);
    printf("display(reverse(list)):\n");
    display(rev);
    printf("length(reverse(list)) = %d\n", length(rev));

    cleanup(rev);
    cleanup(list);

    printf("\n");
}

static void testMixedList(void) {
    printf("------ testMixedList ------\n");

    Value *list = makeNull();
    list = cons(makeInt(7), list);
    list = cons(makeString("tofu"), list);
    list = cons(makeDouble(3.5), list);
    list = cons(makeInt(99), list);

    printf("display(list):\n");
    display(list);
    printf("length(list) = %d\n", length(list));

    Value *rev = reverse(list);
    printf("display(reverse(list)):\n");
    display(rev);
    printf("length(reverse(list)) = %d\n", length(rev));

    cleanup(rev);
    cleanup(list);

    printf("\n");
}

static void testReverseOriginalThenCleanupOriginal(void) {
    printf("------ testReverseOriginalThenCleanupOriginal ------\n");

    Value *list = makeNull();
    list = cons(makeInt(1), list);
    list = cons(makeString("abc"), list);
    list = cons(makeInt(3), list);

    Value *rev = reverse(list);

    printf("original:\n");
    display(list);

    printf("reversed before cleanup(original):\n");
    display(rev);

    cleanup(list);

    printf("reversed after cleanup(original):\n");
    display(rev);

    cleanup(rev);

    printf("\n");
}

static void testReverseCleanupReverseThenUseOriginal(void) {
    printf("------ testReverseCleanupReverseThenUseOriginal ------\n");

    Value *list = makeNull();
    list = cons(makeInt(10), list);
    list = cons(makeString("shared"), list);
    list = cons(makeInt(20), list);

    Value *rev = reverse(list);

    printf("original before cleanup(reverse):\n");
    display(list);

    cleanup(rev);

    printf("original after cleanup(reverse):\n");
    display(list);

    cleanup(list);

    printf("\n");
}

int main(void) {
    testEmptyList();
    testSingleElementList();
    testMixedList();
    testReverseOriginalThenCleanupOriginal();
    testReverseCleanupReverseThenUseOriginal();

    return 0;
}
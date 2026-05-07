#include <stdbool.h>

#ifndef VALUE_H
#define VALUE_H

extern bool repl_mode;
extern bool error_occured;

typedef enum {
    PTR_TYPE,
    INT_TYPE,
    DOUBLE_TYPE,
    STR_TYPE,
    CONS_TYPE,
    NULL_TYPE,
    OPEN_TYPE,
    CLOSE_TYPE,
    BOOL_TYPE,
    SYMBOL_TYPE,
    VOID_TYPE,
    CLOSURE_TYPE,
    PRIMITIVE_TYPE,
    QUOTE_TYPE,
    VARIADIC_LAMBDA_TYPE
} valueType;

struct Value {
    valueType type;
    union {
        void *p;
        int i;
        double d;
        char *s;
        bool b;
        struct ConsCell {
            struct Value *car;
            struct Value *cdr;
        } c;
        struct Closure {
            struct Value *params;
            struct Value *body;
            struct Frame *parent;
        } cl;
        /* A pointer to a C implementation of a Scheme primitive function.
         * Note: `pf' is the variable name I chose for the function pointer.
         */
        struct Value *(*pf)(struct Value *);
    };
};

typedef struct Value Value;

#endif

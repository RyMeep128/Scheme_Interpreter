
#include "value.h"

#ifndef INTERPRETER_H
#define INTERPRETER_H

struct Frame {
    Value *bindings;
    struct Frame *parent;
};
typedef struct Frame Frame;
/*
 * if topframe is NULL, will create new topframe, returns topframe.
 */
Frame *interpret(Value *tree, Frame *topframe);

Value *eval(Value *expr, Frame *frame);

void evaluationError(char *whoDunIt, char *message, Value *expr);
void checkArity(Value *args, int expected, char *op);
void checkMinArity(Value *args, int min, char *op);

Value *apply(Value *function, Value *args);

#endif

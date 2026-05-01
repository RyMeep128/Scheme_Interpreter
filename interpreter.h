
#include "value.h"

#ifndef INTERPRETER_H
#define INTERPRETER_H

struct Frame {
    Value *bindings;
    struct Frame *parent;
};
typedef struct Frame Frame;

void interpret(Value *tree);
Value *eval(Value *expr, Frame *frame);
void evaluationError(char *type, Value *expr, char *error);

#endif

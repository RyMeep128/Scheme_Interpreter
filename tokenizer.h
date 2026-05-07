
#include <stdbool.h>

#include "value.h"

#ifndef TOKENIZER_H
#define TOKENIZER_H

Value *tokenize(bool repl_mode, bool *end_repl);
void displayTokens(Value *list);


#endif


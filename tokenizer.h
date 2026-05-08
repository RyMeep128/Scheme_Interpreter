
#include <stdbool.h>
#include <stdio.h>
#include "value.h"

#ifndef TOKENIZER_H
#define TOKENIZER_H

Value *tokenize(bool *end_repl, FILE *curstream);
void displayTokens(Value *list);


#endif


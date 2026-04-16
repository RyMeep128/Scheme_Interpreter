#include "value.h"
#include "parser.h"
#include "tokenizer.h"
#include "talloc.h"

#include <stdio.h>


int main(void) {
   Value *list = tokenize();
   displayTokens(list); // remove at some point
   Value *tree = parse(list);
   printTree(tree);
   printf("\n");
   tfree();
   return 0;
}

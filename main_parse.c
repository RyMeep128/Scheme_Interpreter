#include "value.h"
#include "parser.h"
#include "tokenizer.h"
#include "talloc.h"

#include <stdio.h>


int main(void) {
   Value *list = tokenize();
   Value *tree = parse(list);
   printTree(tree);
   printf("\n");
   tfree();
   return 0;
}

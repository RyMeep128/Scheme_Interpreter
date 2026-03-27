#include "tokenizer.h"
#include "talloc.h"
#include "linkedlist.h"

int main(void) {
   Value *list = tokenize();
   displayTokens(list);
   tfree();
   return 0;
}

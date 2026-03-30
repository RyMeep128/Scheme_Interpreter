
#include "value.h"
#include "tokenizer.h"


Value *tokenize(void);

void displayTokens(Value *list) {
    assert(list != NULL);
    while(list != NULL) {
        Value *token = car(list);
        switch(token->type) {
            case BOOL_TYPE:
                if(token->b) {
                    printf("#t:boolean\n");
                } else {
                    printf("#f:boolean\n");
                }
                break;
        }
    }
}







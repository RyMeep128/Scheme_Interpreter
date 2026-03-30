
#include "value.h"
#include "linkedlist.h"
#include "tokenizer.h"
#include "talloc.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

Value *tokenizeNumber();
Value *tokenizeBoolean();
Value *tokenizeIdentifier();
Value *tokenizeString();
Value *tokenizeList();


Value *tokenize(void) {
    Value *list = makeNull();

    char charRead;
    charRead = fgetc(stdin);



    while (charRead != EOF) {

        if (charRead == '#') {
            list = cons(tokenizeBoolean(), list);
        }
        else if (strpbrk(&charRead, ".+-1234567890") != NULL) {
            list = cons(tokenizeNumber(), list);
        }
        else if (charRead == '"') {
            list = cons(tokenizeString(), list);
        }
        else if (charRead == '\'') { // TODO: IS THIS THE INTENDED WAY TO PROCESS LISTS?
            list = cons(tokenizeList(), list);
        }
        else if ((charRead >= 65 && charRead <= 122) || (strpbrk(&charRead, "!$%&*/:<=>?~_^") != NULL)) {
            list = cons(tokenizeIdentifier(), list);
        }
        else if (charRead == '(') {
            Value *newToken = talloc(sizeof(Value));
            newToken->type = OPEN_TYPE;
            strcpy("(\0", newToken->s);
            list = cons(newToken, list);
        }
        else if (charRead == ')') {
            Value *newToken = talloc(sizeof(Value));
            newToken->type = CLOSE_TYPE;
            strcpy(")\0", newToken->s);
            list = cons(newToken, list);
        }

        charRead = fgetc(stdin);
    }

    return list;
}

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







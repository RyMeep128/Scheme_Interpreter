#include "value.h"
#include "linkedlist.h"
#include "tokenizer.h"
#include "talloc.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

bool isDelimiter(char c) {
    return strchr(" \t\n;()\"", c) != NULL;
}

bool isDigit(char c) {
    return strchr("0123456789", c) != NULL;
}

char charErrorCheck(int val){
    assert(val != -1 && "EOF, Bad token");
    return (char)val;
}


Value *tokenizeNumber(void){
    Value *newToken = talloc(sizeof(Value));
    //Assume int
    newToken->type = INT_TYPE;
    int val = getchar();
    char charRead = charErrorCheck(val);

    bool haveSeenDot = false;
    bool haveSeenLeading = false;

    char *buff = talloc(4); //Size?


    while(!isDelimiter(charRead)){
        if(isDigit(charRead)){

        }
        else if(charRead == '+' || charRead == '-'){
            if(haveSeenLeading){
                printf("Syntax Error, Invalid Syntax\n");
                texit(-1);
            }
            //Look ahead and make sure there is a number
            val = getchar();
            char lookAhead = charErrorCheck(val);

        }
        else if(charRead == '.'){
            if(haveSeenDot){
                printf("Syntax Error, Invalid Syntax\n");
                texit(-1);
            }
            haveSeenDot = true;
        }
    }

    ungetc(charRead, stdin); //Put back the delimiter

    if(haveSeenDot){//Is it a float?
        newToken->type = DOUBLE_TYPE;
        newToken->d = atof(buff);
    }else{
        newToken->i = atoi(buff);
    }

    return NULL;
}

Value *tokenizeBoolean(void) {
    Value *newToken = talloc(sizeof(Value));
    newToken->type = BOOL_TYPE;
    char charRead = getchar();
    char nextChar = getchar();
    if (!isDelimiter(nextChar)) {
        printf("read-syntax: bad syntax `#%c%c`\n", charRead, nextChar);
        texit(-1);
    }
    ungetc(nextChar, stdin);

    switch (charRead) {
        case 'T':
        case 't':
            newToken->b = true;
            break;
        case 'F':
        case 'f':
            newToken->b = false;
            break;
        default:
            printf("read-syntax: bad syntax `#%c`\n", charRead);
            texit(-1);
    }

    return newToken;
}

Value *tokenizeIdentifier(void){
    return NULL;
}

Value *tokenizeString(void) {
    Value *newToken = talloc(sizeof(Value));
    newToken->type = STR_TYPE;
    newToken->s = talloc(sizeof(char) * 2);

    *(newToken->s) = '\0';
    char buf[2];

    buf[1] = '\0';
    char charRead = getchar();
    while (charRead != '"') {
        if (charRead == EOF) {
            printf("Syntax Error, String: %s, was unclosed!\n", newToken->s);
            texit(-1);
        }
        buf[0] = charRead;
        newToken->s = strcat(newToken->s, buf);

        if (charRead == '\'') {
            charRead = getchar();
            buf[0] = charRead;
            newToken->s = strcat(newToken->s, buf);
        }
        charRead = getchar();

    }

    return newToken;
}

void removeComment(void) {
    int charRead = getchar();
    while (charRead != '\n' && charRead != EOF) {
        charRead = getchar();
    }
}

Value *tokenize(void) {
    Value *list = makeNull();

    char charRead;
    charRead = fgetc(stdin);

    while (charRead != EOF) {

        if (charRead == ';') {
            removeComment();
        }
        else if (charRead == '#') {
            list = cons(tokenizeBoolean(), list);
        }
        else if (strchr(".+-1234567890", charRead) != NULL) {
            list = cons(tokenizeNumber(), list);
        }
        else if (charRead == '"') {
            list = cons(tokenizeString(), list);
        }
        else if (charRead == '\'') {
            Value *newToken = talloc(sizeof(Value));
            newToken->s = talloc(sizeof(char) * 5);
            newToken->type = SYMBOL_TYPE;
            strcpy(newToken->s, "QUOTE");
            list = cons(newToken, list);
        }
        else if ((charRead >= 'A' && charRead <= 'z') || (strchr("!$%&*/:<=>?~_^", charRead) != NULL)) {
            list = cons(tokenizeIdentifier(), list);
        }
        else if (charRead == '(') {
            Value *newToken = talloc(sizeof(Value));
            newToken->s = talloc(sizeof(char) * 2);
            newToken->type = OPEN_TYPE;
            strcpy(newToken->s, "(");
            list = cons(newToken, list);
        }
        else if (charRead == ')') {
            Value *newToken = talloc(sizeof(Value));
            newToken->s = talloc(sizeof(char) * 2);
            newToken->type = CLOSE_TYPE;
            strcpy(newToken->s, ")");
            list = cons(newToken, list);
        } else {
            tokenizeIdentifier();
        }

        charRead = fgetc(stdin);
    }

    list = reverse(list);
    return list;
}

void displayTokens(Value *list) {
    assert(list != NULL);

    while(list->type != NULL_TYPE) {
        Value *token = car(list);
        assert(token != NULL && token->type != NULL_TYPE);
        switch(token->type) {
            case BOOL_TYPE:
                if(token->b) {
                    printf("#t:boolean\n");
                } else {
                    printf("#f:boolean\n");
                }
                break;
            case INT_TYPE:
                printf("%d:integer\n", token->i);
                break;
            case DOUBLE_TYPE:
                printf("%f:float\n", token->d);
                break;
            case STR_TYPE:
                assert(token->s != NULL);
                printf("\"%s\":string\n", token->s);
                break;
            case SYMBOL_TYPE:
                assert(token->s != NULL);
                printf("%s:symbol\n", token->s);
                break;
            case OPEN_TYPE:
                assert(token->s != NULL);
                printf("%s:open\n", token->s);
                break;
            case CLOSE_TYPE:
                assert(token->s != NULL);
                printf("%s:close\n", token->s);
                break;
            default:
                printf("display tokens error: UNRECOGIZED TYPE\n");
                texit(-2);
        }
    list = cdr(list);
    }
}

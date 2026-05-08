#include "tokenizer.h"
#include "linkedlist.h"
#include "talloc.h"
#include "value.h"
#include "vector.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

FILE *stream;

void handleError(int errorCode) {
    if (repl_mode) {
        error_occured = true;
    } else {
        texit(errorCode);
    }
}

/*
 * Determines whether a character is a tokenizer delimiter.
 * Delimiters include whitespace, semicolons, parentheses, double quotes,
 * and EOF.
 * @param c  The character to test.
 * @returns true if c is a delimiter character; otherwise false.
 */
bool isDelimiter(char c) {
    return strchr(" \t\n;()\"'", c) != NULL || c == EOF;
}

/*
 * Determines whether a character is one of the recognized escape characters
 * used in string literals.
 * @param c  The character to test.
 * @returns true if c is a supported escape character; otherwise false.
 */
bool isEscape(char c) { return strchr("\t\n\'\"", c) != NULL; }

/*
 * Determines whether a character is a decimal digit.
 * @param c  The character to test.
 * @returns true if c is in the range '0' through '9'; otherwise false.
 */
bool isDigit(char c) { return strchr("0123456789", c) != NULL; }

/*
 * Reads one character from standard input and returns it as a char.
 * This is used as a thin wrapper around getc(stream).
 * @param None.
 * @returns The next character read from stdin, cast to char.
 */
char charErrorCheck(void) {
    int val = getc(stream);
    return (char)val;
}

/*
 * Tokenizes a numeric literal beginning with the provided character.
 * Supports optional leading '+' or '-', and at most one decimal point.
 * @param charRead  The first character already read for the number token.
 * @returns A newly allocated Value containing either INT_TYPE or
 * DOUBLE_TYPE.
 * @exception Prints a syntax error and exits if the numeric format is invalid.
 */
Value *tokenizeNumber(char charRead) {
    Value *newToken = talloc(sizeof(Value));

    bool haveSeenDot = false;
    bool haveSeenLeading = false;

    Vector *str = talloc(sizeof(Vector));
    init(str, 8);

    char buff[2];
    buff[1] = '\0';

    while (!isDelimiter(charRead) && charRead != EOF) {
        if (error_occured) {
            return NULL;
        }
        if (isDigit(charRead)) {
            push(str, charRead);
        } else if (charRead == '+' || charRead == '-') {
            if (haveSeenLeading) {
                printf("read-syntax: Invalid Syntax, multiple + or -\n");
                handleError(-1);
            } else if (str->size != 0) {
                printf("read-syntax: Invalid Syntax, can not have +/- in the "
                       "middle of a number\n");
                handleError(-1);
            }
            haveSeenLeading = true;

            // Look ahead and make sure there is a number
            char lookAhead = charErrorCheck();
            if (isDigit(lookAhead) || lookAhead == '.') {
                ungetc(lookAhead, stream);
                push(str, charRead);
            } else {
                printf("read-syntax: Invalid Syntax, not a number\n");
                handleError(-1);
            }

        } else if (charRead == '.') {
            if (haveSeenDot) {
                printf("read-syntax: Invalid Syntax, multiple \".\"\n");
                handleError(-1);
            }
            haveSeenDot = true;
            char lookAhead = charErrorCheck();
            if (isDigit(lookAhead) ||
                (isDelimiter(lookAhead) && str->size != 0)) {
                push(str, charRead);
            } else {
                printf("read-syntax: illegal use of `.`\n");
                handleError(-1);
            }
            ungetc(lookAhead, stdin);
        } else {
            printf("read-syntax: illegal number character %c\n", charRead);
            handleError(-1);
        }

        charRead = charErrorCheck();
    }

    ungetc(charRead, stream); // Put back the delimiter

    if (haveSeenDot) { // Is it a float?
        newToken->type = DOUBLE_TYPE;
        push(str, '\0');
        newToken->d = atof(str->data);
    } else {
        newToken->type = INT_TYPE;
        push(str, '\0');
        newToken->i = atoi(str->data);
    }

    return newToken;
}

/*
 * Tokenizes a boolean literal beginning immediately after '#'.
 * Accepts #t, #T, #f, and #F only, followed by a delimiter.
 * @param None.
 * @returns A newly allocated Value of type BOOL_TYPE.
 * @exception Prints a syntax error and exits if the boolean token is invalid.
 */
Value *tokenizeBoolean(void) {
    Value *newToken = talloc(sizeof(Value));
    newToken->type = BOOL_TYPE;
    char charRead = getc(stream);
    char nextChar = getc(stream);
    if (!isDelimiter(nextChar)) {
        printf("read-syntax: bad syntax `#%c%c`\n", charRead, nextChar);
        handleError(-1);
    }
    ungetc(nextChar, stream);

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
        handleError(-1);
    }
    if (error_occured) {
        return NULL;
    }

    return newToken;
}

/*
 * Tokenizes an identifier or symbol beginning with the provided first
 * character, consuming characters until a delimiter is found.
 * @param first  The first character of the identifier, already read.
 * @returns A newly allocated Value of type SYMBOL_TYPE containing the
 * identifier text.
 */
Value *tokenizeIdentifier(char first) {
    Value *newToken = talloc(sizeof(Value));
    char charRead = getc(stream);

    newToken->type = SYMBOL_TYPE;

    Vector *str = talloc(sizeof(Vector));
    init(str, 8);
    push(str, first);

    while (!isDelimiter(charRead) && charRead != EOF) {
        push(str, charRead);
        charRead = getc(stream);
    }
    push(str, '\0');
    newToken->s = str->data;

    ungetc(charRead, stream);
    return newToken;
}

/*
 * Tokenizes a string literal, processing supported escape sequences until the
 * closing double quote is reached.
 * @param None.
 * @returns A newly allocated Value of type STR_TYPE containing the parsed
 * string contents.
 * @exception Prints a syntax error and exits if the string is unterminated.
 */
Value *tokenizeString(void) {
    Value *newToken = talloc(sizeof(Value));
    char charRead = getc(stream);

    newToken->type = STR_TYPE;

    Vector *str = talloc(sizeof(Vector));
    init(str, 8);

    while (charRead != '"') {
        if (error_occured) {
            return NULL;
        }
        if (charRead == EOF) {
            printf("read-syntax: String: %s, was unclosed!\n", newToken->s);
            handleError(-1);
        }

        if (charRead == '\\') {
            char lookAhead = getc(stream);
            switch (lookAhead) {
            case 'n':
                push(str, '\n');
                break;
            case 't':
                push(str, '\t');
                break;
            case '"':
                push(str, '\"');
                break;
            case '\'':
                push(str, '\'');
                break;
            case '\\':
                push(str, '\\');
                break;
            default:
                push(str, charRead);
                ungetc(lookAhead, stdin);
            }

        } else {
            push(str, charRead);
        }

        charRead = getc(stream);
    }
    push(str, '\0');
    newToken->s = str->data;

    return newToken;
}

/*
 * Consumes characters from standard input until the end of the current line
 * or EOF, effectively skipping a comment.
 * @param None.
 * @returns No return value.
 */
void removeComment(void) {
    int charRead = getc(stream);
    while (charRead != '\n' && charRead != EOF) {
        charRead = getc(stream);
    }
}

/*
 * Reads tokens from standard input and constructs a linked list of token
 * Values in input order.
 * Handles comments, booleans, numbers, strings, quotes, identifiers, and
 * parentheses.
 * @param None.
 * @returns A linked list of token Values terminated by NULL_TYPE.
 * @exception Prints a syntax error and exits if illegal input is encountered.
 */
Value *tokenize(bool *end_repl, FILE *curstream) {
    Value *list = makeNull();
    stream = curstream;
    char charRead;
    charRead = getc(stream);
    int depth = 0;

    while (charRead != EOF || (repl_mode && (depth == 0) && charRead == '\n')) {
        if (error_occured) {
            return NULL;
        }
        if (charRead == ';') { // COMMENTS
            removeComment();
        } else if (charRead == '#') { // BOOLS
            list = cons(tokenizeBoolean(), list);

        } else if (strchr(".+-1234567890", charRead) != NULL) { // NUMBERS
            if (charRead == '+' || charRead == '-') {           // Is + or -
                char lookAhead = getc(stream);
                if (isDelimiter(lookAhead)) { // Look ahead and check
                    ungetc(lookAhead, stream);
                    list = cons(tokenizeIdentifier(charRead),
                                list); // Send into ID
                } else {               // It is a number
                    ungetc(lookAhead, stream);
                    list = cons(tokenizeNumber(charRead),
                                list); // Send into number
                }
            } else { // It is just a regular number
                list = cons(tokenizeNumber(charRead), list);
            }
            // End NUMBERS
        } else if (charRead == '"') {
            list = cons(tokenizeString(), list);
        } else if (charRead == '\'') {
            Value *newToken = talloc(sizeof(Value));
            newToken->s = talloc(sizeof(char) * 2);
            newToken->type = QUOTE_TYPE;
            strcpy(newToken->s, "'");
            list = cons(newToken, list);
        } else if ((charRead >= 'A' && charRead <= 'z') ||
                   (strchr("!$%&*/:<=>?~_^", charRead) != NULL)) {
            list = cons(tokenizeIdentifier(charRead), list);
        } else if (charRead == '(') {
            depth++;
            Value *newToken = talloc(sizeof(Value));
            newToken->s = talloc(sizeof(char) * 2);
            newToken->type = OPEN_TYPE;
            strcpy(newToken->s, "(");
            list = cons(newToken, list);
        } else if (charRead == ')') {
            depth--;
            Value *newToken = talloc(sizeof(Value));
            newToken->s = talloc(sizeof(char) * 2);
            newToken->type = CLOSE_TYPE;
            strcpy(newToken->s, ")");
            list = cons(newToken, list);
        } else if (!isDelimiter(charRead)) {
            printf("read-syntax: illegal use of %c\n", charRead);
            handleError(-1);
        }
        if (charRead == '\n' && repl_mode) {
            if (depth == 0)
                break;
            printf(". ");
        }

        charRead = getc(stream);
    }
    if (charRead == EOF && end_repl != NULL) {
        *end_repl = true;
    }
    list = reverse(list);
    return list;
}

/*
 * Prints each token in the list along with its token classification.
 * Output format is one token per line as value:type.
 * @param list  The linked list of tokens to display.
 * @returns No return value.
 * @exception Exits if an unrecognized token type is encountered.
 */
void displayTokens(Value *list) {
    assert(list != NULL);

    while (list->type != NULL_TYPE) {
        Value *token = car(list);
        assert(token != NULL && token->type != NULL_TYPE);
        switch (token->type) {
        case BOOL_TYPE:
            if (token->b) {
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

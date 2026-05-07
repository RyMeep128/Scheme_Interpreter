
<<<<<<< HEAD
// This define must remain to enable fileno as it is an exteded feature
// of ISO C. Since it enables feature in stdio.h define must be above it
#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <unistd.h>
#include <stdio.h>
=======
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
>>>>>>> 681ff68fdb24dc2e1006a9c14b1e47a0939f46fb

#include "interpreter.h"
#include "parser.h"
#include "talloc.h"
#include "tokenizer.h"
#include "value.h"


bool repl_mode = false; // GLOBAL VERAIBLE
bool error_occured = false;

int main(void) {


    if (isatty(fileno(stdin))) {
        repl_mode = true;
    }

    if (!repl_mode) {
        Value *list = tokenize(NULL);
        Value *tree = parse(list);
        interpret(tree, NULL);
        texit(0);
    } else {
        printf("REPL MODE (PRESS CTRL+D OR CTRL+C TO EXIT)\n");
        bool *end_repl = talloc(sizeof(bool));
        Frame *topframe;
        topframe = NULL;
        *end_repl = false;
        do {
            printf("> ");
            Value *list = tokenize(end_repl);
            Value *tree;
            if (!error_occured) {
                tree = parse(list);
            }
            if (!error_occured) {
                topframe = interpret(tree, topframe);
            }
            error_occured = false;
        } while (!*end_repl);
        printf("\n");
        texit(0);
    }
}

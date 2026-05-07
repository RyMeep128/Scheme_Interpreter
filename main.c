
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "interpreter.h"
#include "parser.h"
#include "talloc.h"
#include "tokenizer.h"
#include "value.h"

int main(int argc, char **argv) {

    bool repl_mode = false;

    if (argc > 1) {
        if (strcmp(argv[1], "repl") == 0) {
            repl_mode = true;
        }
    }

    if (!repl_mode) {
        Value *list = tokenize(repl_mode, NULL);
        Value *tree = parse(list);
        interpret(tree, NULL);
        tfree();
        return 0;
    } else {
        printf("REPL MODE (PRESS CTRL+D OR CTRL+C TO EXIT)\n");
        bool *end_repl = talloc(sizeof(bool));
        Frame *topframe;
        topframe = NULL;
        *end_repl = false;
        do {
            printf("> ");
            Value *list = tokenize(repl_mode, end_repl);
            Value *tree = parse(list);
            topframe = interpret(tree, topframe);
        } while (!*end_repl);
        printf("\n");
        tfree();
        return -1;
    }
}

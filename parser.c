

#include "linkedlist.h"
#include "talloc.h"
#include "value.h"

#include <assert.h>
#include <stdio.h>

Value *addToParseTree(Value *tree, int *depth, Value *token) {

    if (token->type != CLOSE_TYPE) {
        tree = cons(token, tree);
    } else {
		
        (*depth)--;
    }

}

Value *parse(Value *tokens) {
	Value *tree = makeNull();
	Value *current = tokens;

	int depth = 0;

	assert(current != NULL && "Error (parse): null pointer");

	while (!isNull(current)) {
		Value *token = car(current);
		tree = addToParseTree(tree, &depth, token);
		current = cdr(current);
	}

	if (depth != 0) {
		if (depth > 0) {
			printf("Syntax error: not enough close parentheses");
		}
		if (depth < 0) {
			printf("Syntax error: too many close parentheses");
		}
		texit(-1);
	}

	return tree;
}

void printTree(Value *tree);

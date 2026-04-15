

#include "linkedlist.h"
#include "talloc.h"
#include "value.h"
#include <stdbool.h>


#include <assert.h>
#include <stdio.h>

bool isOpen(Value *token){
	return (token->type == OPEN_TYPE);
}

Value *pop(Value **stack){
	Value *top = car(*stack);
	*stack = cdr(*stack);
	return top;
}


Value *addToParseTree(Value *tree, int *depth, Value *token) {
	//Get the next token done before this
	if (token->type != CLOSE_TYPE) { //if the token is anything other than Close type
		if(token->type == OPEN_TYPE){
			(*depth)++;
		}
        tree = cons(token, tree);
    } else { // Otherwise the token is close type, 
			  // repeatedly pop items from the stack until you pop off a OPEN_TYPE, push that list back
				//onto the stack

		Value *subTree = makeNull();
		
		Value *cur = makeNull();
		while(cur->type != OPEN_TYPE){
			cur = pop(&tree);
			if(!isOpen(cur)){
				subTree = cons(cur,subTree);
			}
		}
		
		tree = cons(subTree, tree);  
		(*depth)--;
    }

	return tree;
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
			printf("Syntax error: not enough close parentheses\n");
		}
		if (depth < 0) {
			printf("Syntax error: too many close parentheses\n");
		}
		texit(-1);
	}

	return tree;
}

void printTree(Value *tree){
	tree = reverse(tree);
	display(tree);
}

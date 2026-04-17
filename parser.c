#include "linkedlist.h"
#include "talloc.h"
#include "value.h"
#include <stdbool.h>

#include <assert.h>
#include <stdio.h>

/*
 * Determines whether the given token is an open parenthesis token.
 * @param token  Pointer to the Value being checked.
 * @returns true if token->type is OPEN_TYPE; otherwise false.
 */
bool isOpen(Value *token){
	return (token->type == OPEN_TYPE);
}

/*
 * Removes and returns the top element of a stack represented as a linked list.
 * Advances the stack pointer to the next node.
 * @param stack  Address of the stack pointer to modify.
 * @returns The Value stored at the top of the stack.
 */
Value *pop(Value **stack){
	Value *top = car(*stack);
	*stack = cdr(*stack);
	return top;
}

/*
 * Incorporates a single token into the parse tree under construction.
 * Non-close tokens are pushed directly onto the tree. When a close
 * parenthesis is encountered, tokens are popped until a matching open
 * parenthesis is found, forming a subtree.
 * @param tree   The current parse stack / partial parse tree.
 * @param depth  Pointer to the current parenthesis nesting depth.
 * @param token  The token to incorporate into the parse tree.
 * @returns The updated parse tree after processing token.
 * @exception Prints a syntax error and exits if a close parenthesis does
 * not have a matching open parenthesis.
 */
Value *addToParseTree(Value *tree, int *depth, Value *token) {
	
	if (token->type != CLOSE_TYPE) { // if the token is anything other than CLOSE_TYPE
		if(token->type == OPEN_TYPE){ 
			(*depth)++;
		}
        tree = cons(token, tree);
    } else { // Otherwise the token is CLOSE_TYPE, 
			// repeatedly pop items from the stack until it pops off a OPEN_TYPE, 
		   // push that list back onto the stack

		Value *subTree = makeNull();
		Value *cur = makeNull();
		bool foundOpenParen = false;
		while(!isNull(tree)){
			cur = pop(&tree);
			if(isOpen(cur)){
				foundOpenParen = true;
				break;
			}
			subTree = cons(cur,subTree);
		}

		if (!foundOpenParen) {
            printf("Syntax error: too many close parentheses\n");
            texit(-1);
        }
		
		tree = cons(subTree, tree);  
		(*depth)--;
    }

	return tree;
}

/*
 * Parses a list of tokens into a parse tree by grouping tokens enclosed
 * in parentheses into nested sublists.
 * @param tokens  The list of tokens to parse.
 * @returns A parse tree represented as a linked list of Values.
 * @exception Prints a syntax error and exits if parentheses are unmatched.
 */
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

/*
 * Prints the parse tree in input order by first reversing the tree and
 * then displaying it.
 * @param tree  The parse tree to print.
 * @returns No return value.
 */
void printTree(Value *tree){
	tree = reverse(tree);
	display(tree);
}


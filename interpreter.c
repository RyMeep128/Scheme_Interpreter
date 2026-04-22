
#include "interpreter.h"
#include "linkedlist.h"
#include "stdlib.h"
#include "talloc.h"
#include "value.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

void interpret(Value *tree) {
	// Make parent frame
	// Go through our entire parse tree
	Frame *supremeParentFrameOfUltimateProportions = talloc(sizeof(Frame));
	supremeParentFrameOfUltimateProportions->parent = NULL;
	supremeParentFrameOfUltimateProportions->bindings = makeNull();

	Value *cur = reverse(tree);
	while (!isNull(cur)) {
		Value *result =
			eval(car(cur), supremeParentFrameOfUltimateProportions);
		Value *value = cons(result, makeNull());
		display(value);
		printf("\n");
		cur = cdr(cur);
	}
}

void evaluationError() {
	printf("evaluation error\n");
	texit(-1);
}

Value *lookUpSymbol(Value *symb, Frame *frame) {
	// While not at parent frame
	// while this frame is not null
	// do we have a binding?
	Frame *curFrame = frame;

	while (curFrame != NULL) {

		Value *curBindings = curFrame->bindings;
		while (!isNull(curBindings)) {

			if (!strcmp(car(car(curBindings))->s,
						symb->s)) { // Strcmp returns 0 if true
				return cdr(car(curBindings));
			}

			curBindings = cdr(curBindings);
		}
		curFrame = curFrame->parent;
	}

	evaluationError();
	return NULL; // Should never get here. Makes the compiler happy
}

Value *evalIf(Value *args, Frame *frame) {
	Value *test = eval(car(args), frame);
	Value *consquent = car(cdr(args));
	bool hasAlt = !isNull(cdr(cdr(args)));
	Value *alt = makeNull();
	if(hasAlt) {
		alt = car((cdr(cdr(args))));
	}

	if (!(test->type == BOOL_TYPE && test->b == false)) {
		return eval(consquent, frame);
	} else if (hasAlt) {
		return eval(alt, frame);
	} else {
		return eval(makeNull(), frame);
	}
}

Value *evalLet(Value *args, Frame *frame) {
	Frame *newFrame = talloc(sizeof(Frame));
	newFrame->parent = frame;

	Value *newBindings = makeNull();
	Value *curArg = car(args);
	while (!isNull(curArg)) {
		if(length(car(curArg)) != 2 || car(curArg)->type != CONS_TYPE) {
			printf("let: bad syntax (not an identifier and expression for a binding)\n");
			evaluationError();
		}
		Value *symb = car(car(curArg));
		if (symb->type != SYMBOL_TYPE) {
			printf("syntax error in use of LET\n");
			evaluationError();
		}
		Value *expr = car(cdr(car(curArg)));
		Value *result = eval(expr, frame);
		Value *consCell = cons(symb, result);

		newBindings = cons(consCell, newBindings);

		curArg = cdr(curArg);
	}

	newFrame->bindings = newBindings;

	return eval(car(cdr(args)), newFrame);
}

Value *eval(Value *expr, Frame *frame) {
	assert(expr != NULL && "Error (eval): null pointer");
	Value *result = makeNull();


	switch (expr->type) {
		// atoms
		case INT_TYPE:
		case BOOL_TYPE:
		case DOUBLE_TYPE:
		case STR_TYPE:
			return expr;
			break;

		case SYMBOL_TYPE:
			return lookUpSymbol(expr, frame);
			break;
		// Special Forms
		case CONS_TYPE: {
			int expr_length = length(expr);
			Value *first = car(expr);
			if (length(expr) <= 1) {
				printf("NO ARGS TO CONS, ERROR\n");
				evaluationError();
			}
			Value *args = cdr(expr);

			// Sanity and error checking on first...

			if (!strcmp(first->s, "if")) {
				if (expr_length < 3 || expr_length > 4) {
					printf("IF requires at least 2 args `if test cons` or 3 args `if test cons alt`, but %i args were found.\n", expr_length-1);
					evaluationError();
				} else {
					result = evalIf(args, frame);
				}
			} else if (!strcmp(first->s, "quote")) {
				result = car(args);
			} else if (!strcmp(first->s, "let")) {
				if (expr_length == 3 && car(args)->type == CONS_TYPE && car(car(args))->type == CONS_TYPE) {
					result = evalLet(args, frame);
				} else {
					printf("syntax error in use of LET\n");
					evaluationError();
				}
			}
			// ... other special forms here ...

			else {
				// not a recognized special form
				evaluationError();
			}
			break;
		}
		case NULL_TYPE:
		break;
		default:
			printf("Apply or do something here, but we don't have that yet");
			return expr;
	}

	return result;
}

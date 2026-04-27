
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

bool doesSymbolExistInFrame(Value *symb, Frame *frame){
	Value *curBindings = frame->bindings;
		while (!isNull(curBindings)) {
			Value *binding = car(curBindings);
        	Value *boundSymbol = car(binding);

       		 if (!strcmp(boundSymbol->s, symb->s)) {
        	    return true;
        	}

			curBindings = cdr(curBindings);
		}

	return false;
}

void evaluationError(char* type, Value* expr, char* error) {
   printf("---------------------\nevaluation error: more info to follow\n\n");

   if (error != NULL){
	   printf("%s: %s in: ", type, error);
	   display(expr);
	   printf("\n");
   } else {
	   printf("%s: bad syntax in: ", type);
	   display(expr);
	   printf("\n");
   }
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

			if (!strcmp(car(car(curBindings))->s, symb->s)) { // Strcmp returns 0 if true
				return cdr(car(curBindings));
			}

			curBindings = cdr(curBindings);
		}
		curFrame = curFrame->parent;
	}

	evaluationError(symb->s, cons(symb, makeNull()), "undefined;\n cannot reference an identifier before its definition\n");
	return NULL; // Should never get here. Makes the compiler happy
}

Value *evalIf(Value *args, Frame *frame) {
	Value *test = eval(car(args), frame);
	Value *consquent = car(cdr(args));
	bool hasAlt = !isNull(cdr(cdr(args)));
	Value *alt = makeNull();
	if (hasAlt) {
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
    if (length(args) != 2) {
		evaluationError("let", args, NULL);
    }

	Frame *newFrame = talloc(sizeof(Frame));
	newFrame->parent = frame;

	Value *newBindings = makeNull();
	Value *curArg = car(args);
	newFrame->bindings = makeNull();

    if (!(curArg->type == CONS_TYPE || curArg->type == NULL_TYPE)) {
      evaluationError("let", args, NULL);
    }  

	while (!isNull(curArg)) {
		if (car(curArg)->type != CONS_TYPE || length(car(curArg)) != 2) {
			evaluationError("let", args, "bad syntax (not an identifier and expression for a binding)");
		}
		Value *symb = car(car(curArg));
		if (symb->type != SYMBOL_TYPE) {
			evaluationError("let", args, "(binding name is not a symbol)");
		}


		if (doesSymbolExistInFrame(symb, newFrame)){
			evaluationError("let", args, "Duplicate Identifer");
		}

		Value *expr = car(cdr(car(curArg)));
		Value *result = eval(expr, frame);
		Value *consCell = cons(symb, result);

	    newBindings = cons(consCell, newBindings);

		curArg = cdr(curArg);
		newFrame->bindings = newBindings;
	}


	return eval(car(cdr(args)), newFrame);
}

Value *evalLambda(Value *args, Frame *parent){
	Value *closure = makeNull();
	closure->type = CLOSURE_TYPE;

	Value *params = car(args);
	Value *body = makeNull();
	body = cons(cdr(args), body);

	closure->cl.params = params;
	closure->cl.body = body;
	closure->cl.parent = parent; 

	return closure;
}

Value *apply(Value *function, Value *args){
	Frame *newFrame = talloc(sizeof(Frame));
	newFrame->parent = function->cl.parent;
	Value *functionParams = function->cl.params;
	
	if(length(functionParams) != length(args)){
		evaluationError("Arity Mismatch", functionParams,"Number of arguments given do not match the formal parameter list");
	}


	Value* bindings = makeNull();

	Value *curArg = args;
	Value *curFormal = functionParams;
	while(!isNull(curArg)){
		Value *consCell = cons(car(curFormal), car(curArg));

		bindings = cons(consCell, bindings);
	
		curArg = cdr(curArg);
		curFormal = cdr(curFormal);
	}

	newFrame->bindings = bindings;
	
	Value *curBody = car(function->cl.body);
	Value *result;
	while(!isNull(curBody)){
		result = eval(car(curBody), newFrame);
		

		curBody = cdr(curBody);
	}
	return result;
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
			// Does this work.
			// if (length(expr) <= 1) {
			// 	evaluationError("cons_type", cons(first, makeNull()), "Expected Cons_type, but no cdr found");
			// }
			Value *args = cdr(expr);

			// Sanity and error checking on first...
			
			if (first->type == SYMBOL_TYPE && !strcmp(first->s, "if")) {
				if (expr_length < 3 || expr_length > 4) {
					printf("\nIF requires at least 2 args `if test cons` or 3 args `if test cons alt`, but %i args were found.\n", expr_length-1);
					evaluationError("if", expr, NULL);
				} else {
					result = evalIf(args, frame);
				}
			} else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "quote")) {
            if (expr_length != 2){
               evaluationError("quote", expr, NULL);
            }
				result = car(args);
			} else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "let")) {
				result = evalLet(args, frame);
			}
			 else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "lambda")) {
				result = evalLambda(args, frame);
			}

			// ... other special forms here ...

			else {
				//Nothing else, evaluate, then apply :)
				Value *evalList = makeNull();

				Value *curEval = expr;
				while(!isNull(curEval)){
					evalList = cons(eval(car(curEval), frame), evalList);
					curEval = cdr(curEval);
				}

				evalList = reverse(evalList);

				result = apply(car(evalList), cdr(evalList));
			}
			break;
		}
		case NULL_TYPE:
			break;
		default:{
			printf("Do something here\n");
			break;
		}
	}

	return result;
}

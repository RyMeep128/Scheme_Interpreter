
#include "interpreter.h"
#include "linkedlist.h"
#include "parser.h"
#include "primitive_functions.h"
#include "talloc.h"
#include "tokenizer.h"
#include "value.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

Value *evalLoad(Value *arg, Frame *frame);

void bind(char *name, Value *(*function)(Value *), Frame *frame) {
    Value *value = makeNull();
    value->type = PRIMITIVE_TYPE;
    value->pf = function;
    Value *symb = makeNull();
    symb->type = SYMBOL_TYPE;
    symb->s = name;
    Value *consCell = cons(symb, value);
    frame->bindings = cons(consCell, frame->bindings);
}

void bindPrimitiveFunctions(Frame *frame) {
    bind("+", primitiveAdd, frame);
    bind("-", primitiveSub, frame);
    bind("*", primMult, frame);
    bind("/", primDivide, frame);

    bind("=", primEqual, frame);
    bind("<", primLessThan, frame);
    bind(">", primGreaterThan, frame);
    bind("<=", primLessThanOrEqual, frame);
    bind(">=", primGreaterThanOrEqual, frame);
    bind("modulo", primModulo, frame);
    bind("%", primModulo, frame);

    bind("null?", primIsNull, frame);
    bind("pair?", primIsPair, frame);

    bind("car", primCar, frame);
    bind("cdr", primCdr, frame);
    bind("cons", primCons, frame);
    bind("display", primDisplay, frame);
    bind("newline", primNewline, frame);
    bind("list", primList, frame);
    bind("eq?", primTrueEq, frame);
    bind("equal?", primRecEq, frame);
    bind("zero?", primZero, frame);
    bind("apply", primApply, frame);
    bind("procedure?", primProcedure, frame);
    bind("number?", primNumber, frame);

    Value *default_file = makeNull();
    default_file = cons(makeString("lists.scm"), default_file);
    evalLoad(default_file, frame);
}

Frame *interpret(Value *tree, Frame *topframe) {

    Frame *top;
    if (topframe == NULL) {
        // Make parent frame
        // Go through our entire parse tree

        top = talloc(sizeof(Frame));
        top->parent = NULL;
        top->bindings = makeNull();

        // Bind primitive functions in the top frame
        bindPrimitiveFunctions(top);
    } else {
        top = topframe;
    }

    Value *cur = reverse(tree);
    while (!isNull(cur)) {
        Value *result = eval(car(cur), top);
        if (error_occured) {
            return topframe;
        }
        if (result->type != VOID_TYPE) {
            Value *value = result;
            display(value);
            printf("\n");
        }
        cur = cdr(cur);
    }
    return top;
}

bool doesSymbolExistInFrame(Value *symb, Frame *frame) {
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

bool isReservedWord(Value *symb) {
    return !strcmp(symb->s, "if") || !strcmp(symb->s, "let") ||
           !strcmp(symb->s, "quote") || !strcmp(symb->s, "lambda") ||
           !strcmp(symb->s, "define") || !strcmp(symb->s, "set!") ||
           !strcmp(symb->s, "and") || !strcmp(symb->s, "or") ||
           !strcmp(symb->s, "letrec") || !strcmp(symb->s, "load") ||
           !strcmp(symb->s, "let*") || !strcmp(symb->s, "begin") ||
           !strcmp(symb->s, "cond");
}

Value *applyBody(Value *body, Frame *newFrame) {
    Value *result = makeNull();
    Value *curBody;
    while (!isNull(body)) {
        curBody = car(body);
        result = eval(curBody, newFrame);
        body = cdr(body);
    }

    return result;
}

/*
 * Prints a formatted evaluation error message and terminates execution.
 * @param type   Pointer to a string describing the type or context of the
 * error.
 * @param expr   Pointer to the Value expression where the error occurred.
 * @param error  Pointer to a string containing additional error details, or
 * NULL if the error should be reported as bad syntax.
 * @returns Nothing.
 * @exception Terminates the program by calling texit(-1).
 */
void evaluationError(char *type, Value *expr, char *error) {
    printf("---------------------\nevaluation error: more info to follow\n\n");

    if (error != NULL) {
        printf("%s: %s in: ", type, error);
        display(expr);
        printf("\n");
    } else {
        printf("%s: bad syntax in: ", type);
        display(expr);
        printf("\n");
    }
    if (repl_mode) {
        error_occured = true;
    } else {
        texit(-1);
    }
}

Value *lookUpSymbol(Value *symb, Frame *frame) {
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

    evaluationError(
        symb->s, cons(symb, makeNull()),
        "undefined;\n cannot reference an identifier before its definition\n");
    return NULL; // actually useful because of REPL mode
}

Value *evalLoad(Value *arg, Frame *frame) {

    Value *filearg = car(arg);
    char *filepath = NULL;
    if (filearg->type == STR_TYPE) {
        filepath = filearg->s;
    } else if (filearg->type == SYMBOL_TYPE) {
        Value *rval = lookUpSymbol(filearg, frame);
        if (rval->type == STR_TYPE) {
            filepath = filearg->s;
        } else {
            evaluationError("load", rval,
                            "contract violation, expected path-string");
            return NULL;
        }
    }
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        printf("load: FILE NOT FOUND\n");
        if (repl_mode) {
            error_occured = true;
            return NULL;
        } else {
            texit(-1);
        }
    }
    bool oldreplmode = repl_mode;
    repl_mode = false;
    Value *list = tokenize(NULL, fp);
    Value *tree = parse(list);
    repl_mode = oldreplmode;

    Value *cur = reverse(tree);
    Value *value = NULL;
    while (!isNull(cur)) {
        Value *result = eval(car(cur), frame);
        if (error_occured) {
            return NULL;
        }
        if (result->type != VOID_TYPE) {
            value = result;
        }
        cur = cdr(cur);
    }
    if (value == NULL) {
        Value *result = talloc(sizeof(Value));
        result->type = VOID_TYPE;
        return eval(result, frame);
    }
    return value;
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
        Value *result = talloc(sizeof(Value));
        result->type = VOID_TYPE;
        return result;
    }
}

Value *evalLet(Value *args, Frame *frame) {
    if (length(args) < 2) {
        evaluationError("let", args, NULL);
        return NULL;
    }

    Frame *newFrame = talloc(sizeof(Frame));
    newFrame->parent = frame;

    Value *newBindings = makeNull();
    Value *curArg = car(args);
    newFrame->bindings = makeNull();

    if (!(curArg->type == CONS_TYPE || curArg->type == NULL_TYPE)) {
        evaluationError("let", args, NULL);
        return NULL;
    }

    while (!isNull(curArg)) {
        if (car(curArg)->type != CONS_TYPE || length(car(curArg)) != 2) {
            evaluationError(
                "let", args,
                "bad syntax (not an identifier and expression for a binding)");
            return NULL;
        }
        Value *symb = car(car(curArg));
        if (symb->type != SYMBOL_TYPE) {
            evaluationError("let", args, "binding name is not a symbol");
            return NULL;
        }

        if (doesSymbolExistInFrame(symb, newFrame)) {
            evaluationError("let", args, "Duplicate Identifer");
            return NULL;
        }

        if (isReservedWord(symb)) {
            evaluationError("let", args,
                            "binding name cannot be a reserved word");
            return NULL;
        }

        Value *expr = car(cdr(car(curArg)));
        Value *result = eval(expr, frame);
        Value *consCell = cons(symb, result);

        newBindings = cons(consCell, newBindings);

        curArg = cdr(curArg);
        newFrame->bindings = newBindings;
    }

    Value *body = cdr(args);

    return applyBody(body, newFrame);
}

Value *evalLetStar(Value *args, Frame *frame) {
    if (length(args) < 2) {
        evaluationError("let*", args, NULL);
        return NULL;
    }

    Value *params = car(args);
    Value *body = cdr(args);
    Frame *oldFrame = frame;

    if (!(params->type == CONS_TYPE || params->type == NULL_TYPE)) {
        evaluationError("let*", args, NULL);
        return NULL;
    }
    
    while (!isNull(params)) {
        if (car(params)->type != CONS_TYPE || length(car(params)) != 2) {
            evaluationError(
                "let*", args,
                "bad syntax (not an identifier and expression for a binding)");
            return NULL;
        }

        Frame *newFrame = talloc(sizeof(Frame));
        newFrame->parent = oldFrame;
        Value *curBinding = car(params);

        Value *symb = car(curBinding);
        if (symb->type != SYMBOL_TYPE) {
            evaluationError("let*", args, "binding name is not a symbol");
            return NULL;
        }

        if (isReservedWord(symb)) {
            evaluationError("let*", args,
                            "binding name cannot be a reserved word");
            return NULL;
        }

        Value *val = cdr(curBinding);
        Value *result = eval(car(val), oldFrame);
        Value *consCell = cons(symb, result);
        newFrame->bindings = cons(consCell, makeNull());

        oldFrame = newFrame;
        params = cdr(params);
    }

    return applyBody(body, oldFrame);
}

Value *evalLetrec(Value *args, Frame *frame) {
    if (length(args) < 2) {
        evaluationError("letrec", args, NULL);
        return NULL;
    }

    Frame *newFrame = talloc(sizeof(Frame));
    newFrame->parent = frame;

    Value *newBindings = makeNull();
    Value *curArg = car(args);
    newFrame->bindings = makeNull();

    while (!isNull(curArg)) {
        Value *symb = car(car(curArg));
        newBindings = cons(cons(symb, makeNull()),
                           newBindings);  // Reserve a spot for recusion
        newFrame->bindings = newBindings; // set up new frame to eval on
        curArg = cdr(curArg);
    }

    if (!(curArg->type == CONS_TYPE || curArg->type == NULL_TYPE)) {
        evaluationError("letrec", args, NULL);
        return NULL;
    }

    curArg = car(args);
    while (!isNull(curArg)) {
        if (car(curArg)->type != CONS_TYPE || length(car(curArg)) != 2) {
            evaluationError(
                "letrec", args,
                "bad syntax (not an identifier and expression for a binding)");
            return NULL;
        }
        Value *symb = car(car(curArg));
        if (symb->type != SYMBOL_TYPE) {
            evaluationError("letrec", args, "binding name is not a symbol");
            return NULL;
        }
        if (isReservedWord(symb)) {
            evaluationError("letrec", args,
                            "binding name cannot be a reserved word");
            return NULL;
        }
        Value *expr = car(cdr(car(curArg)));
        Value *result = eval(expr, newFrame);
        Value *curBindings = newFrame->bindings;
        while (!isNull(curBindings)) {
            if (!strcmp(car(car(curBindings))->s,
                        symb->s)) { // Strcmp returns 0 if true
                Value *freshVal = talloc(sizeof(Value));
                *freshVal = *result;
                car(curBindings)->c.cdr = freshVal;
                break;
            }
            curBindings = cdr(curBindings);
        }
        curArg = cdr(curArg);
    }

    Value *result = makeNull();
    Value *body = cdr(args);
    while (!isNull(body)) {
        Value *curBody = car(body);

        body = cdr(body);
        if (isNull(body)) {
            result = eval(curBody, newFrame);
        } else {
            eval(curBody, newFrame);
        }
    }

    return result;
}

Value *evalLambda(Value *args, Frame *parent) {
    if (length(args) < 2) {
        evaluationError("lambda", args, "expected parameters and body");
        return NULL;
    }
    Value *closure = talloc(sizeof(Value));
    Value *params = car(args);
    Value *body = cdr(args);

    if (isNull(car(body))) {
        evaluationError(
            "lambda", args,
            "missing procedure expression\n probably originally (), which is "
            "an illegal empty application in: (#<procedure>)");
        return NULL;
    }

    if (params->type != CONS_TYPE && params->type != SYMBOL_TYPE &&
        params->type != NULL_TYPE) {
        evaluationError("lambda", args,
                        "formal parameter list is not a proper list");
        return NULL;
    }

    closure->type = CLOSURE_TYPE;
    closure->cl.params = params;
    closure->cl.body = body;
    closure->cl.parent = parent;

    if (params->type == SYMBOL_TYPE) {
        if (isReservedWord(params)) {
            evaluationError("lambda", args,
                            "formal parameter cannot be a reserved word");
            return NULL;
        }

        closure->type = VARIADIC_LAMBDA_TYPE;
        return closure;
    }

    Value *paramNames = makeNull();
    while (!isNull(params)) {
        Value *curParam = params;

        if (curParam->type == CONS_TYPE) {
            curParam = car(params);
        }
        if (curParam->type != SYMBOL_TYPE) {
            evaluationError("lambda", args, "formal parameter is not a symbol");
            return NULL;
        }

        if (isReservedWord(curParam)) {
            evaluationError("lambda", args,
                            "formal parameter cannot be a reserved word");
            return NULL;
        }

        Value *seen = paramNames;
        while (!isNull(seen)) {
            if (!strcmp(car(seen)->s, curParam->s)) {
                evaluationError("lambda", args, "Duplicate Identifier");
                return NULL;
            }
            seen = cdr(seen);
        }
        paramNames = cons(curParam, paramNames);

        if (params->type == CONS_TYPE) {
            params = cdr(params);
        }
    }

    return closure;
}

Value *evalDefine(Value *args, Frame *frame) {
    if (frame->parent != NULL) {
        evaluationError("define", args,
                        "\'define\' is not being used at the top level");
        return NULL;
    } else {
        Value *symb = car(args);

        if (symb->type != SYMBOL_TYPE) {
            evaluationError("define", args, "binding name is not a symbol");
            return NULL;
        }

        if (isReservedWord(symb)) {
            evaluationError("define", args,
                            "binding name cannot be a reserved word");
            return NULL;
        }

        Value *result = eval(car(cdr(args)), frame);
        if (doesSymbolExistInFrame(symb, frame)) {
            // switch this to set! once we have it!!!!!
            // (set! symb result)
            Value *consCell = cons(symb, result);
            frame->bindings = cons(consCell, frame->bindings);
        } else {
            Value *consCell = cons(symb, result);
            frame->bindings = cons(consCell, frame->bindings);
        }
    }

    return voidValue();
}

Value *evalSetBang(Value *args, Frame *frame) {
    if (length(args) != 2) {
        evaluationError("set!", args, "expected 2 arguments");
        return NULL;
    }
    Value *symb = car(args);
    Value *val = eval(car(cdr(args)), frame);
    if (symb->type != SYMBOL_TYPE) {
        evaluationError("set!", args, "first argument is not a symbol");
        return NULL;
    }

    Value *result = lookUpSymbol(symb, frame);
    *result = *val;
    return voidValue();
}

Value *applyVariadic(Value *function, Value *args) {
    Frame *newFrame = talloc(sizeof(Frame));
    newFrame->parent = function->cl.parent;
    Value *formalParams = function->cl.params;
    Value *body = function->cl.body;

    if (formalParams->type != SYMBOL_TYPE) {
        evaluationError("apply", formalParams,
                        "variadic lambda parameter must be a symbol");
        return NULL;
    }

    Value *binding = cons(formalParams, args);
    newFrame->bindings = cons(binding, makeNull());

    return applyBody(body, newFrame);
}

Value *apply(Value *function, Value *args) {
    if (error_occured) {
        return NULL;
    }
    if (function->type == PRIMITIVE_TYPE) {
        return (function->pf)(args);
    }

    if (function->type != CLOSURE_TYPE &&
        function->type != VARIADIC_LAMBDA_TYPE) {
        evaluationError("apply", cons(function, args),
                        "first element is not a function");
        return NULL;
    }

    if (function->type == VARIADIC_LAMBDA_TYPE) {
        return applyVariadic(function, args);
    }

    Frame *newFrame = talloc(sizeof(Frame));
    newFrame->parent = function->cl.parent;
    Value *formalParams = function->cl.params;
    Value *body = function->cl.body;

    if (length(formalParams) != length(args)) {
        evaluationError(
            "Arity Mismatch", formalParams,
            "Number of arguments given do not match the formal parameter list");
        return NULL;
    }

    Value *bindings = makeNull();
    Value *curArg;
    Value *curFormal;
    // YOU KNOW. I DIDN'T EXPECT MY PROBLEM TO BE FROM HERE!!!
    // FIXED BUT FOREVER BRAIN DAMAGED - TANNER
    while (!isNull(args)) {
        curArg = car(args);
        curFormal = car(formalParams);
        Value *freshVal = talloc(sizeof(Value));
        *freshVal = *curArg;
        Value *consCell = cons(curFormal, freshVal);
        bindings = cons(consCell, bindings);
        args = cdr(args);
        formalParams = cdr(formalParams);
    }
    newFrame->bindings = bindings;
    return applyBody(body, newFrame);
}

Value *evalAnd(Value *args, Frame *frame) {
    if (length(args) == 0) {
        return makeBool(true);
    }

    Value *curArg;
    while (!isNull(args)) {
        curArg = car(args);
        Value *evaluatedArg = eval(curArg, frame);
        if (evaluatedArg->type != BOOL_TYPE || evaluatedArg->b == false) {
            return evaluatedArg;
        }
        args = cdr(args);
    }

    return makeBool(true);
}

Value *evalOr(Value *args, Frame *frame) {
    if (length(args) == 0) {
        return makeBool(false);
    }

    Value *curArg;
    while (!isNull(args)) {
        curArg = car(args);
        Value *evaluatedArg = eval(curArg, frame);
        if (evaluatedArg->type != BOOL_TYPE || evaluatedArg->b == true) {
            return evaluatedArg;
        }
        args = cdr(args);
        curArg = evaluatedArg; // In case this is the last loop
    }

    return curArg;
}

Value *evalBegin(Value *args, Frame *frame) {
    Value *result;
    while (!isNull(args)) {
        Value *cur = car(args);
        result = eval(cur, frame);
        args = cdr(args);
    }
    return result;
}

Value *evalCond(Value *args, Frame *frame) {
    while (!isNull(args)) {
        Value *cur = car(args);
        if (cur->type != CONS_TYPE) {
            evaluationError("cond", args, NULL);
            return NULL;
        }
        if (car(cur)->type == SYMBOL_TYPE && !strcmp(car(cur)->s, "else")) {
            if (!isNull(cdr(args))) {
                evaluationError("cond", args, "bad syntax (\'else\' clause must be last)");
                return NULL;
            }
            return eval(car(cdr(cur)), frame);
        }
        Value *test = eval(car(cur), frame);
        if (test->type == BOOL_TYPE && test->b == false) {
            args = cdr(args);
        } else {
            return eval(car(cdr(cur)), frame);
        }
    }
    
    Value *result = makeNull();
    result->type = VOID_TYPE;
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
        int exprLength = length(expr);
        Value *first = car(expr);
        Value *args = cdr(expr);

        // Sanity and error checking on first...
        if (first->type == SYMBOL_TYPE && !strcmp(first->s, "if")) {
            if (exprLength < 3 || exprLength > 4) {
                printf("\nIF requires at least 2 args `if test cons` or 3 "
                       "args "
                       "`if test cons alt`, but %i args were found.\n",
                       exprLength - 1);
                evaluationError("if", expr, NULL);
                return NULL;
            } else {
                result = evalIf(args, frame);
            }
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "quote")) {
            if (exprLength != 2) {
                evaluationError("quote", expr, NULL);
                return NULL;
            }
            result = car(args);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "let")) {
            result = evalLet(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "lambda")) {
            result = evalLambda(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "set!")) {
            result = evalSetBang(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "and")) {
            result = evalAnd(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "or")) {
            result = evalOr(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "let*")) {
            result = evalLetStar(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "begin")) {
            result = evalBegin(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "cond")) {
            result = evalCond(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "define")) {
            if (exprLength != 3) {
                evaluationError("define", expr,
                                "use of \'define\' does not match \'(define "
                                "var expr)\' syntax");
                return NULL;
            }
            result = evalDefine(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "letrec")) {
            result = evalLetrec(args, frame);
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "load")) {
            result = evalLoad(args, frame);
        }
        // ... other special forms here ...

        else {
            // nothing else, evaluate, then apply
            Value *evalList = makeNull();
            Value *curEval;
            while (!isNull(expr)) {
                curEval = car(expr);
                evalList = cons(eval(curEval, frame), evalList);
                expr = cdr(expr);
            }
            evalList = reverse(evalList);
            result = apply(car(evalList), cdr(evalList));
        }
        break;
    }
    case NULL_TYPE:
        evaluationError("eval", expr,
                        "missing procedure expression\n probably "
                        "originally (), which is "
                        "an illegal empty application in: (#<procedure>)");
        return NULL;
        break;
    case VOID_TYPE:
        break;
    default: {
        printf("Do something here\n");
        break;
    }
    }

    return result;
}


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

#define MAX_EVAL_DEPTH 10000
static int eval_depth = 0;

Value *bindValue(Value *binding, Frame *frame) {
    Value *symb = car(binding);
    Value *val = car(cdr(binding));
    Value *result = eval(val, frame);

    Value *consCell = cons(symb, result);
    return consCell;
}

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
        mark(top);
        markChildren(cur);
        sweep();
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
 * Prints a formatted evaluation error message and stops the current
 * evaluation.
 * @param whoDunIt  Pointer to a string naming the form or function where the
 * error occurred.
 * @param message   Pointer to a string describing why evaluation failed.
 * @param expr      Pointer to the Value expression associated with the error.
 * @returns No return value.
 * @exception Sets the REPL error flag when in REPL mode; otherwise terminates
 * the program by calling texit(-1).
 */
void evaluationError(char *whoDunIt, char *message, Value *expr) {
    printf("--------evaluation error--------\n\n\n");
    printf("  in: %s\n", whoDunIt);
    printf("  reason: %s\n", message);
    printf("  expression: ");
    display(expr);
    printf("\n");

    if (repl_mode) {
        error_occured = true;
    } else {
        texit(-1);
    }
}

/*
 * Reports a bad-syntax evaluation error for the given form.
 * @param whoDunIt  Pointer to a string naming the form where the error
 * occurred.
 * @param expr      Pointer to the Value expression with invalid syntax.
 * @returns No return value.
 * @exception Delegates to evaluationError.
 */
void syntaxError(char *whoDunIt, Value *expr) {
    evaluationError(whoDunIt, "bad syntax", expr);
}

/*
 * Reports an exact-arity evaluation error with expected and received counts.
 * @param who       Pointer to a string naming the form or function where the
 * error occurred.
 * @param expected  Required number of arguments.
 * @param received  Actual number of arguments supplied.
 * @param expr      Pointer to the Value expression associated with the error.
 * @returns No return value.
 * @exception Delegates to evaluationError.
 */
void arityError(char *who, int expected, int received, Value *expr) {
    char message[128];
    snprintf(message, sizeof(message),
             "arity mismatch; expected %d argument%s, received %d", expected,
             expected == 1 ? "" : "s", received);

    // I hope Dr. Yang appreciates my good grammar - Ryan

    evaluationError(who, message, expr);
}

/*
 * Reports malformed binding syntax for let-like forms.
 * @param who   Pointer to a string naming where the error occurred.
 * @param expr  Pointer to the Value expression containing malformed bindings.
 * @returns No return value.
 * @exception Delegates to evaluationError.
 */
void bindingSyntaxError(char *who, Value *expr) {
    evaluationError(
        who,
        "bad syntax (expected an identifier and expression for each binding)",
        expr);
}

/*
 * Verifies that an argument list has exactly the required number of elements.
 * @param args      Pointer to the argument list to inspect.
 * @param expected  Required number of arguments.
 * @param op        Pointer to a string naming the function being
 * checked.
 * @returns No return value.
 * @exception Reports an arity error when the argument count is not exact.
 */
void checkArity(Value *args, int expected, char *op) {
    int received = length(args);
    if (received != expected) {
        arityError(op, expected, received, args);
    }
}

/*
 * Verifies that an argument list has at least the required number of elements.
 * @param args  Pointer to the argument list to inspect.
 * @param min   Minimum number of arguments required.
 * @param op    Pointer to a string naming the function being checked.
 * @returns No return value.
 * @exception Reports an evaluation error when too few arguments are supplied.
 */
void checkMinArity(Value *args, int min, char *op) {
    int received = length(args);
    if (received < min) {
        char message[128];
        snprintf(message, sizeof(message),
                 "arity mismatch: expected at least %d argument%s, received %d",
                 min, min == 1 ? "" : "s", received);
        evaluationError(op, message, args);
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
        "lookup",
        "undefined;\n cannot reference an identifier before its definition\n",
        symb);
    return NULL; // actually useful because of REPL mode
}

Value *evalLoad(Value *arg, Frame *frame) {
    checkArity(arg, 1, "load");
    if (car(arg)->type != STR_TYPE && car(arg)->type != SYMBOL_TYPE) {
        evaluationError("load", "contract violation, expected path-string",
                        arg);
        return NULL;
    }

    Value *filearg = car(arg);
    char *filepath = NULL;
    if (filearg->type == STR_TYPE) {
        filepath = filearg->s;
    } else if (filearg->type == SYMBOL_TYPE) {
        Value *rval = lookUpSymbol(filearg, frame);
        if (rval->type == STR_TYPE) {
            filepath = rval->s;
        } else {
            evaluationError("load", "contract violation, expected path-string",
                            filearg);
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
    fclose(fp);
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
    checkMinArity(args, 2, "let");

    Frame *newFrame = talloc(sizeof(Frame));
    newFrame->parent = frame;

    Value *newBindings = makeNull();
    Value *curArg = car(args);
    newFrame->bindings = makeNull();

    if (!(curArg->type == CONS_TYPE || curArg->type == NULL_TYPE)) {
        syntaxError("let", args);
        return NULL;
    }

    while (!isNull(curArg)) {
        if (car(curArg)->type != CONS_TYPE || length(car(curArg)) != 2) {
            bindingSyntaxError("let", args);
            return NULL;
        }
        Value *symb = car(car(curArg));
        if (symb->type != SYMBOL_TYPE) {
            evaluationError("let", "binding name is not a symbol", args);
            return NULL;
        }

        if (doesSymbolExistInFrame(symb, newFrame)) {
            evaluationError("let", "Duplicate Identifier", args);
            return NULL;
        }

        if (isReservedWord(symb)) {
            evaluationError("let", "binding name cannot be a reserved word",
                            args);
            return NULL;
        }

        Value *consCell = bindValue(car(curArg), frame);
        newBindings = cons(consCell, newBindings);

        curArg = cdr(curArg);
        newFrame->bindings = newBindings;
    }

    Value *body = cdr(args);

    return applyBody(body, newFrame);
}

Value *evalLetStar(Value *args, Frame *frame) {
    checkMinArity(args, 2, "let*");

    Value *params = car(args);
    Value *body = cdr(args);
    Frame *oldFrame = frame;

    if (!(params->type == CONS_TYPE || params->type == NULL_TYPE)) {
        syntaxError("let*", args);
        return NULL;
    }

    while (!isNull(params)) {
        if (car(params)->type != CONS_TYPE || length(car(params)) != 2) {
            bindingSyntaxError("let*", args);
            return NULL;
        }

        Frame *newFrame = talloc(sizeof(Frame));
        newFrame->parent = oldFrame;
        Value *curBinding = car(params);

        Value *symb = car(curBinding);
        if (symb->type != SYMBOL_TYPE) {
            evaluationError("let*", "binding name is not a symbol", args);
            return NULL;
        }

        if (isReservedWord(symb)) {
            evaluationError("let*", "binding name cannot be a reserved word",
                            args);
            return NULL;
        }

        Value *consCell = bindValue(curBinding, oldFrame);
        newFrame->bindings = cons(consCell, makeNull());

        oldFrame = newFrame;
        params = cdr(params);
    }

    return applyBody(body, oldFrame);
}

Value *evalLetrec(Value *args, Frame *frame) {
    checkMinArity(args, 2, "letrec");

    Frame *newFrame = talloc(sizeof(Frame));
    newFrame->parent = frame;

    Value *newBindings = makeNull();
    Value *curArg = car(args);
    if (!(curArg->type == CONS_TYPE || curArg->type == NULL_TYPE)) {
        syntaxError("letrec", args);
        return NULL;
    }
    newFrame->bindings = makeNull();

    while (!isNull(curArg)) {
        if (car(curArg)->type != CONS_TYPE || length(car(curArg)) != 2) {
            bindingSyntaxError("letrec", args);
            return NULL;
        }

        Value *symb = car(car(curArg));

        if (symb->type != SYMBOL_TYPE) {
            evaluationError("letrec", "binding name is not a symbol", args);
            return NULL;
        }

        if (isReservedWord(symb)) {
            evaluationError("letrec", "binding name cannot be a reserved word",
                            args);
            return NULL;
        }

        if (doesSymbolExistInFrame(symb, newFrame)) {
            evaluationError("letrec", "Duplicate Identifier", args);
            return NULL;
        }

        newBindings = cons(cons(symb, makeNull()),
                           newBindings);  // Reserve a spot for recusion
        newFrame->bindings = newBindings; // set up new frame to eval on
        curArg = cdr(curArg);
    }

    curArg = car(args);
    while (!isNull(curArg)) {

        Value *symb = car(car(curArg));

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
    checkMinArity(args, 2, "lambda");
    Value *closure = talloc(sizeof(Value));
    Value *params = car(args);
    Value *body = cdr(args);

    if (isNull(car(body))) {
        evaluationError(
            "lambda",
            "missing procedure expression\n probably originally (), which is "
            "an illegal empty application in: (#<procedure>)",
            args);
        return NULL;
    }

    if (params->type != CONS_TYPE && params->type != SYMBOL_TYPE &&
        params->type != NULL_TYPE) {
        evaluationError("lambda", "formal parameter list is not a proper list",
                        args);
        return NULL;
    }

    closure->type = CLOSURE_TYPE;
    closure->cl.params = params;
    closure->cl.body = body;
    closure->cl.parent = parent;

    if (params->type == SYMBOL_TYPE) {
        if (isReservedWord(params)) {
            evaluationError("lambda",
                            "formal parameter cannot be a reserved word", args);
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
            evaluationError("lambda", "formal parameter is not a symbol", args);
            return NULL;
        }

        if (isReservedWord(curParam)) {
            evaluationError("lambda",
                            "formal parameter cannot be a reserved word", args);
            return NULL;
        }

        Value *seen = paramNames;
        while (!isNull(seen)) {
            if (!strcmp(car(seen)->s, curParam->s)) {
                evaluationError("lambda", "Duplicate Identifier", args);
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
        evaluationError("define",
                        "\'define\' is not being used at the top level", args);
        return NULL;
    } else {
        Value *symb = car(args);

        if (symb->type != SYMBOL_TYPE) {
            evaluationError("define", "binding name is not a symbol", args);
            return NULL;
        }

        if (isReservedWord(symb)) {
            evaluationError("define", "binding name cannot be a reserved word",
                            args);
            return NULL;
        }

        Value *consCell = bindValue(args, frame);
        frame->bindings = cons(consCell, frame->bindings);
    }

    return voidValue();
}

Value *evalSetBang(Value *args, Frame *frame) {
    checkArity(args, 2, "set!");
    Value *symb = car(args);
    Value *val = eval(car(cdr(args)), frame);
    if (symb->type != SYMBOL_TYPE) {
        evaluationError("set!", "first argument is not a symbol", args);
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
        evaluationError("apply", "variadic lambda parameter must be a symbol",
                        formalParams);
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
        evaluationError("apply", "first element is not a function",
                        cons(function, args));
        return NULL;
    }

    if (function->type == VARIADIC_LAMBDA_TYPE) {
        return applyVariadic(function, args);
    }

    Frame *newFrame = talloc(sizeof(Frame));
    newFrame->parent = function->cl.parent;
    Value *formalParams = function->cl.params;
    Value *body = function->cl.body;

    checkArity(args, length(formalParams), "apply");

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
    Value *evaluatedArg = makeNull();
    while (!isNull(args)) {
        curArg = car(args);
        evaluatedArg = eval(curArg, frame);
        if (evaluatedArg->type == BOOL_TYPE && evaluatedArg->b == false) {
            return makeBool(false);
        }

        args = cdr(args);
    }

    return evaluatedArg;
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
    Value *result = voidValue();
    while (!isNull(args)) {
        Value *cur = car(args);
        result = eval(cur, frame);
        args = cdr(args);
    }
    return result;
}

Value *evalCond(Value *args, Frame *frame) {
    Value *curArgs = args;
    while (!isNull(curArgs)) {
        Value *cur = car(curArgs);
        if (cur->type != CONS_TYPE) {
            syntaxError("cond", curArgs);
            return NULL;
        }
        if (car(cur)->type == SYMBOL_TYPE && !strcmp(car(cur)->s, "else")) {
            if (!isNull(cdr(curArgs))) {
                evaluationError("cond",
                                "bad syntax (\'else\' clause must be last)",
                                curArgs);
                return NULL;
            }
            if (length(cur) < 2) {
                evaluationError(
                    "cond", "each clause must contain a test and expression",
                    curArgs);
                return NULL;
            }
        }
        curArgs = cdr(curArgs);
    }
    curArgs = args;
    while (!isNull(curArgs)) {
        Value *cur = car(curArgs);
        if (car(cur)->type == SYMBOL_TYPE && !strcmp(car(cur)->s, "else")) {
            return eval(car(cdr(cur)), frame);
        }
        Value *test = eval(car(cur), frame);
        if (test->type == BOOL_TYPE && test->b == false) {
            curArgs = cdr(curArgs);
        } else {
            if (length(cur) < 2) {
                evaluationError(
                    "cond", "each clause must contain a test and expression",
                    curArgs);
                return NULL;
            }
            return eval(car(cdr(cur)), frame);
        }
    }

    Value *result = makeNull();
    result->type = VOID_TYPE;
    return result;
}

Value *eval(Value *expr, Frame *frame) {
    assert(expr != NULL && "Error (eval): null pointer");
    eval_depth++;
    if (eval_depth > MAX_EVAL_DEPTH) {
        evaluationError("eval",
                        "maximum recursion depth exceeded (possible infinite "
                        "recursion)",
                        expr);
        return NULL;
    }
    Value *result = makeNull();

    switch (expr->type) {
    // atoms
    case INT_TYPE:
    case BOOL_TYPE:
    case DOUBLE_TYPE:
    case STR_TYPE:
        eval_depth--;
        return expr;
        break;
    case SYMBOL_TYPE:
        eval_depth--;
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
                char message[128];
                snprintf(
                    message, sizeof(message),
                    "requires 2 arguments `(if test consequent)` or 3 "
                    "arguments "
                    "`(if test consequent alternate)`, but %d were received",
                    exprLength - 1);
                evaluationError("if", message, expr);
                return NULL;
            } else {
                result = evalIf(args, frame);
            }
        } else if (first->type == SYMBOL_TYPE && !strcmp(first->s, "quote")) {
            checkArity(expr, 2, "quote");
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
                evaluationError("define",
                                "use of \'define\' does not match \'(define "
                                "var expr)\' syntax",
                                expr);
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
        evaluationError("eval",
                        "missing procedure expression\n probably "
                        "originally (), which is "
                        "an illegal empty application in: (#<procedure>)",
                        expr);
        return NULL;
        break;
    case VOID_TYPE:
        break;
    default: {
        printf("Do something here\n");
        break;
    }
    }

    eval_depth--;
    return result;
}

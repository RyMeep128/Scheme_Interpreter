#include "primitive_functions.h"
#include "interpreter.h"
#include "linkedlist.h"
#include "value.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

/*
 * Error Checking Functions and Utilitys
 */

bool isNumber(Value *arg) {
    return (arg->type == INT_TYPE || arg->type == DOUBLE_TYPE);
}

void checkArity(Value *args, int expected, char *op) {
    if (length(args) != expected) {
        char message[128];
        snprintf(message, sizeof(message), "%s: arity mismatch", op);
        evaluationError(
            message, args,
            "the expected number of arguments does not match the given number");
    }
}

void checkMinArity(Value *args, int min, char *op) {
    if (length(args) < min) {
        char message[128];
        snprintf(message, sizeof(message), "%s: arity mismatch", op);
        evaluationError(message, args, "not enough arguments");
    }
}

void errorOnNumberChecks(Value *num, Value *args, char *op) {
    if (!isNumber(num)) {
        char message[128];

        snprintf(message, sizeof(message), "%s: contract violation", op);

        evaluationError(message, args, "expected: number?");
    }
}

void consCellErrorChecks(char *op, Value *arg) {
    if (isNull(arg) || arg->type != CONS_TYPE) {
        char message[128];

        snprintf(message, sizeof(message), "%s: contract violation", op);

        evaluationError(message, arg, "expected: conscell?");
    }
}

/*
 * Mathematical Primitive Functions
 */

Value *primitiveAdd(Value *args) {
    Value *cur = args;
    int sum_i = 0;
    double sum_d = 0;
    bool containsDoubles = false;
    while (!isNull(cur)) {
        Value *num = car(cur);

        errorOnNumberChecks(num, args, "+");

        if (num->type == DOUBLE_TYPE) {
            containsDoubles = true;
            sum_d += num->d;
        } else {
            sum_i += num->i;
        }

        cur = cdr(cur);
    }

    Value *result = makeNull();

    if (containsDoubles) {
        result->type = DOUBLE_TYPE;
        result->d = sum_i + sum_d;
    } else {
        result->type = INT_TYPE;
        result->i = sum_i;
    }

    return result;
}

Value *primitiveSub(Value *args) {
    // error checking on args, a list of inputs
    Value *cur = args;
    int sum_i = 0;
    double sum_d = 0;
    bool containsDoubles = false;

    checkMinArity(args, 1, "-");

    errorOnNumberChecks(car(args), args, "-");

    if (!isNull(cdr(args))) {

        if (car(cur)->type == DOUBLE_TYPE) {
            containsDoubles = true;
            sum_d += car(cur)->d;
        } else {
            sum_i += car(cur)->i;
        }

        cur = cdr(cur);
    }

    while (!isNull(cur)) {
        Value *num = car(cur);
        errorOnNumberChecks(num, args, "-");

        if (num->type == DOUBLE_TYPE) {
            containsDoubles = true;
            sum_d -= num->d;
        } else {
            sum_i -= num->i;
        }

        cur = cdr(cur);
    }

    Value *result = makeNull();

    if (containsDoubles) {
        result->type = DOUBLE_TYPE;
        result->d = sum_i + sum_d;
    } else {
        result->type = INT_TYPE;
        result->i = sum_i;
    }

    return result;
}

Value *primMult(Value *args) {
    Value *cur = args;
    int product_i = 1;
    double product_d = 1;
    bool containsDoubles = false;
    while (!isNull(cur)) {
        Value *num = car(cur);
        errorOnNumberChecks(num, args, "*");

        if (num->type == DOUBLE_TYPE) {
            containsDoubles = true;
            product_d *= num->d;
        } else {
            product_i *= num->i;
        }

        cur = cdr(cur);
    }

    Value *result = makeNull();

    if (containsDoubles) {
        result->type = DOUBLE_TYPE;
        result->d = product_i * product_d;
    } else {
        result->type = INT_TYPE;
        result->i = product_i;
    }

    return result;
}

Value *primDivide(Value *args) {
    // error checking on args, a list of inputs

    Value *cur = args;
    double quotient = 1;

    checkMinArity(args, 1, "/");

    errorOnNumberChecks(car(args), args, "/");

    if (!isNull(cdr(args))) {

        if (car(cur)->type == INT_TYPE) {
            quotient = car(cur)->i;
        } else {
            quotient = car(cur)->d;
        }

        cur = cdr(cur);
    }

    while (!isNull(cur)) {

        Value *num = car(cur);
        errorOnNumberChecks(num, args, "/");

        if (num->type == INT_TYPE) {
            if (num->i == 0) {
                evaluationError("/", args, "division by zero");
            }
            quotient /= num->i;
        } else {
            if (num->d == 0.0) {
                evaluationError("/", args, "division by zero");
            }
            quotient /= num->d;
        }

        cur = cdr(cur);
    }

    Value *result = makeNull();

    result->type = DOUBLE_TYPE;
    result->d = quotient;

    return result;
}

void equalError(char *expected, Value *args, char *op) {
    char message[128];
    snprintf(message, sizeof(message), "%s: contract violation", op);
    evaluationError(message, args, expected);
}

Value *primEqual(Value *args) {
    checkMinArity(args, 2, "=");
    Value *first = car(args);
    Value *result = makeNull();
    result->type = BOOL_TYPE;

    Value *cur = cdr(args);
    while (!isNull(cur)) {
        Value *second = car(cur);

        if (!isNumber(second) || !isNumber(first)) {
            equalError("expected: number? for both arguments", args, "=");
        }

        double firstVal = first->type == INT_TYPE ? first->i : first->d;
        double secondVal = second->type == INT_TYPE ? second->i : second->d;

        result->b = (firstVal == secondVal);

        if (!result->b) {
            return result;
        }

        cur = cdr(cur);
    }
    return result;
}

Value *primLessThan(Value *args) {
    checkMinArity(args, 1, "<");
    Value *first = car(args);
    Value *result = makeNull();
    result->type = BOOL_TYPE;

    errorOnNumberChecks(first, args, "<");

    Value *cur = cdr(args);
    while (!isNull(cur)) {
        Value *second = car(cur);

        errorOnNumberChecks(second, args, "<");

        double firstVal = (first->type == INT_TYPE) ? first->i : first->d;
        double secondVal = (second->type == INT_TYPE) ? second->i : second->d;

        if (!(firstVal < secondVal)) {
            result->b = false;
            return result;
        }

        first = second;
        cur = cdr(cur);
    }
    result->b = true;
    return result;
}

Value *primGreaterThan(Value *args) {
    checkMinArity(args, 1, ">");
    Value *first = car(args);
    Value *result = makeNull();
    result->type = BOOL_TYPE;

    errorOnNumberChecks(first, args, ">");

    Value *cur = cdr(args);
    while (!isNull(cur)) {
        Value *second = car(cur);

        errorOnNumberChecks(second, args, ">");

        double firstVal = (first->type == INT_TYPE) ? first->i : first->d;
        double secondVal = (second->type == INT_TYPE) ? second->i : second->d;

        if (!(firstVal > secondVal)) {
            result->b = false;
            return result;
        }

        first = second;
        cur = cdr(cur);
    }
    result->b = true;
    return result;
}

Value *primLessThanOrEqual(Value *args) {
    checkMinArity(args, 1, "<=");
    Value *first = car(args);
    Value *result = makeNull();
    result->type = BOOL_TYPE;

    errorOnNumberChecks(first, args, "<=");

    Value *cur = cdr(args);
    while (!isNull(cur)) {
        Value *second = car(cur);

        errorOnNumberChecks(second, args, "<=");

        double firstVal = (first->type == INT_TYPE) ? first->i : first->d;
        double secondVal = (second->type == INT_TYPE) ? second->i : second->d;

        if (!(firstVal <= secondVal)) {
            result->b = false;
            return result;
        }

        first = second;
        cur = cdr(cur);
    }
    result->b = true;
    return result;
}

Value *primGreaterThanOrEqual(Value *args) {
    checkMinArity(args, 1, ">=");
    Value *first = car(args);
    Value *result = makeNull();
    result->type = BOOL_TYPE;

    errorOnNumberChecks(first, args, ">=");

    Value *cur = cdr(args);
    while (!isNull(cur)) {
        Value *second = car(cur);

        errorOnNumberChecks(second, args, ">=");

        double firstVal = (first->type == INT_TYPE) ? first->i : first->d;
        double secondVal = (second->type == INT_TYPE) ? second->i : second->d;

        if (!(firstVal >= secondVal)) {
            result->b = false;
            return result;
        }

        first = second;
        cur = cdr(cur);
    }
    result->b = true;
    return result;
}

Value *primModulo(Value *args) {
    checkArity(args, 2, "modulo");
    Value *first = car(args);
    Value *second = car(cdr(args));
    bool firstIsDouble = false;
    bool secondIsDouble = false;

    errorOnNumberChecks(first, args, "modulo");
    errorOnNumberChecks(second, args, "modulo");

    if (first->type == DOUBLE_TYPE) {
        firstIsDouble = true;
    }
    if (second->type == DOUBLE_TYPE) {
        secondIsDouble = true;
    }

    if ((second->type == INT_TYPE && second->i == 0) || (second->type == DOUBLE_TYPE && second->d == 0.0)) {
        evaluationError("modulo: division by zero", args, NULL);
    }

    Value *result = makeNull();
    if (firstIsDouble && secondIsDouble) {
        result->type = DOUBLE_TYPE;
        result->d = first->d - second->d * floor(first->d / second->d);
    } else if (firstIsDouble && !secondIsDouble) {
        result->type = DOUBLE_TYPE;
        result->d = first->d - second->i * floor(first->d / second->i);
    } else if (secondIsDouble && !firstIsDouble) {
        result->type = DOUBLE_TYPE;
        result->d = first->i - second->d * floor(first->i / second->d);
    } else {
        result->type = INT_TYPE;
        result->i = first->i - second->i * (int)floor(first->i / second->i);
    }
    
    return result;
}

/*
 * Type Checking Primitive Functions
 */

Value *primIsNull(Value *arg) {
    // ERROR CHECK, so cool
    checkArity(arg, 1, "null?");
    Value *result = makeNull();
    result->type = BOOL_TYPE;
    result->b = true;

    if (!isNull(car(arg))) {
        result->b = false;
    }

    return result;
}

Value *primIsPair(Value *args) {
    checkArity(args, 1, "pair?");

    Value *result = makeNull();
    result->type = BOOL_TYPE;
    if (car(args)->type == CONS_TYPE) {
        result->b = true;
    } else {
        result->b = false;
    }

    return result;
}

/*
 * Cons Cell Manipulation Primitive Functions
 */

Value *primCar(Value *arg) {
    checkArity(arg, 1, "car");
    consCellErrorChecks("car", car(arg));

    return car(car(arg));
}

Value *primCaar(Value *arg) {
    checkArity(arg, 1, "caar");
    consCellErrorChecks("caar", car(arg));

    Value *first = car(car(arg));
    consCellErrorChecks("caar", first);

    return car(first);
}

Value *primCdr(Value *arg) {
    checkArity(arg, 1, "cdr");
    consCellErrorChecks("cdr", car(arg));
    return cdr(car(arg));
}

Value *primCddr(Value *arg) {
    checkArity(arg, 1, "cddr");
    consCellErrorChecks("cddr", car(arg));
    consCellErrorChecks("cddr", cdr(car(arg)));

    return cdr(cdr(car(arg)));
}

Value *primCadr(Value *arg) {
    checkArity(arg, 1, "cadr");
    consCellErrorChecks("cadr", car(arg));
    Value *rest = cdr(car(arg));
    consCellErrorChecks("cadr", rest);

    return car(rest);
}

Value *primCons(Value *args) {
    checkArity(args, 2, "cons");
    return cons(car(args), car(cdr(args)));
}

/*
 * Display and I/O Primitive Functions
 */

Value *primDisplay(Value *args) {
    // Error checking
    Value *result = makeNull();
    result->type = VOID_TYPE;

    display(car(args));
    printf("\n");
    return result;
}

Value *primNewline(Value *args) {
    checkArity(args, 0, "newline");

    // error checking
    Value *result = makeNull();
    result->type = VOID_TYPE;

    printf("\n");
    return result;
}

Value *primList(Value *args) { return args; }

Value *primTrueEq(Value *args) {
    checkArity(args, 2, "eq?");
    Value *result = makeNull();
    result->type = BOOL_TYPE;
    result->b = true;

    Value *first = car(args);
    Value *second = car(cdr(args));

    if (first->type != second->type) {
        result->b = false;
        return result;
    }

    switch (car(args)->type) {
        case INT_TYPE:
            if (first->i != second->i) {
                result->b = false;
            }
            break;
        case DOUBLE_TYPE:
            if (first->d != second->d) {
                result->b = false;
            }
            break;
        case BOOL_TYPE:
            if (first->b != second->b) {
                result->b = false;
            }
            break;
        case SYMBOL_TYPE:
            if (strcmp(first->s, second->s) != 0) {
                result->b = false;
            }
            break;
        case NULL_TYPE:
            result->b = true;
            break;
        case CLOSURE_TYPE:
            if (first != second) {
                result->b = false;
            }
            break;
        default:
            if (first != second) {
                result->b = false;
            }
            break;
    }

    return result;
}

Value *primRecEq(Value *args) {
    checkArity(args, 2, "equal?");
    Value *result = makeNull();
    result->type = BOOL_TYPE;
    result->b = true;

    Value *first = car(args);
    Value *second = car(cdr(args));

    if (first->type != second->type) {
        result->b = false;
        return result;
    }

    Value *consCell1; // compiler yells if these aren't defined up here
    Value *consCell2;

    switch (car(args)->type) {
        case INT_TYPE:
            if (first->i != second->i) {
                result->b = false;
            }
            break;
        case DOUBLE_TYPE:
            if (first->d != second->d) {
                result->b = false;
            }
            break;
        case BOOL_TYPE:
            if (first->b != second->b) {
                result->b = false;
            }
            break;
        case STR_TYPE:
        case SYMBOL_TYPE:
            if (strcmp(first->s, second->s) != 0) {
                result->b = false;
            }
            break;
        case NULL_TYPE:
            result->b = true;
            break;
        case CLOSURE_TYPE:
            if (first != second) {
                result->b = false;
            }
            break;
        case CONS_TYPE:
            consCell1 = makeNull();
            consCell1 = cons(car(second), consCell1);
            consCell1 = cons(car(first), consCell1);

            consCell2 = makeNull();
            consCell2 = cons(cdr(second), consCell2);
            consCell2 = cons(cdr(first), consCell2);

            result->b = primRecEq(consCell1)->b && primRecEq(consCell2)->b;
            break;
        default:
            if (first != second) {
                result->b = false;
            }
            break;
    }

    return result;
}

Value *primZero(Value *args) {
    checkArity(args, 1, "zero?");

    Value *result = makeNull();
    result->type = BOOL_TYPE;
    result->b = true;

    Value *send = cons(makeInt(0), args);

    if (primEqual(send)->b == false) {
        result->b = false;
    }

    return result;
}

bool isList(Value *value) {
    while (value->type == CONS_TYPE) {
        value = cdr(value);
    }

    return value->type == NULL_TYPE;
}

Value *primApply(Value *args) {
    checkArity(args, 2, "apply");

    if (isList(car(cdr(args))) == false) {
        evaluationError("apply", args, "argument is not a list");
    }

    return apply(car(args), car(cdr(args)));
}

Value *primProcedure(Value *args) {
    checkArity(args, 1, "procedure?");

    Value *result = makeNull();
    result->type = BOOL_TYPE;
    if (car(args)->type == CLOSURE_TYPE || car(args)->type == PRIMITIVE_TYPE) {
        result->b = true;
    } else {
        result->b = false;
    }

    return result;
}

Value *primNumber(Value *args) {
    checkArity(args, 1, "number?");

    Value *result = makeNull();
    result->type = BOOL_TYPE;
    if (car(args)->type == INT_TYPE || car(args)->type == DOUBLE_TYPE) {
        result->b = true;
    } else {
        result->b = false;
    }

    return result;
}

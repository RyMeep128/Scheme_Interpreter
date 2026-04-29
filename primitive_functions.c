#include "primitive_functions.h"
#include "value.h"
#include "linkedlist.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "interpreter.h"

bool isNumber(Value *arg){
    return (arg->type == INT_TYPE || arg->type == DOUBLE_TYPE);
}

void checkArity(Value *args, int expected, char *op) {
    if (length(args) != expected) {
        char message[128];
        snprintf(message, sizeof(message), "%s: arity mismatch", op);
        evaluationError(message, args,
            "the expected number of arguments does not match the given number");
    }
}

void errorOnNumberChecks(Value *num,Value *args, char* op){
    if(!isNumber(num)){
        char message[128];

        snprintf(message, sizeof(message), "%s: contract violation", op);

        evaluationError(message, args, "expected: number?");
    }
}

Value *primitiveAdd(Value *args) {
   Value *cur = args;
   int sum_i = 0;
   double sum_d = 0;
   bool containsDoubles = false;
   while(!isNull(cur)){
        Value *num = car(cur);

        errorOnNumberChecks(num, args, "+");

        if(num->type == DOUBLE_TYPE){
            containsDoubles = true;
            sum_d += num->d;
        }else{
            sum_i += num->i;
        }

        cur = cdr(cur);
   }

    Value *result = makeNull();

    if(containsDoubles){
        result->type = DOUBLE_TYPE;
        result->d = sum_i + sum_d;
    } else{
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
   
   if(isNull(args)){
        evaluationError("Arity Mismatch", args, " the expected number of arguments does not match the given number");
   }


    errorOnNumberChecks(car(args), args, "-");

   if(isNull(cdr(args))){
    goto SUBTRACT;
   }

    if(car(cur)->type == DOUBLE_TYPE){
            containsDoubles = true;
            sum_d += car(cur)->d;
        }else{
            sum_i += car(cur)->i;
        }

    cur = cdr(cur);

SUBTRACT:
   while(!isNull(cur)){
        Value *num = car(cur);
        errorOnNumberChecks(num, args, "-");

        if(num->type == DOUBLE_TYPE){
            containsDoubles = true;
            sum_d -= num->d;
        }else{
            sum_i -= num->i;
        }

        cur = cdr(cur);
   }

    
    Value *result = makeNull();

    if(containsDoubles){
        result->type = DOUBLE_TYPE;
        result->d = sum_i + sum_d;
    } else{
        result->type = INT_TYPE;
        result->i = sum_i;
    }

    return result;
    
}

Value *primIsNull(Value *arg){
    //ERROR CHECK, so cool
    checkArity(arg, 1, "null?");
    Value *result = makeNull();
    result->type = BOOL_TYPE;
    result->b = true;

    if(!isNull(car(arg))){
        result->b = false;
    }
    

    return result;

}


void consCellErrorChecks(char* op, Value *arg){

    if(isNull(arg) || arg->type != CONS_TYPE){
        char message[128];

        snprintf(message, sizeof(message), "%s: contract violation", op);

        evaluationError(message, arg, "expected: conscell?");
    }

}





Value *primCar(Value *arg){
    //Error checking
    consCellErrorChecks("Car", car(arg));

    return car(car(arg));
}

Value *primCaar(Value *arg){
    consCellErrorChecks("Car", car(arg));

    Value *first = car(car(arg));
    consCellErrorChecks("Car", first);

    return car(first);
}

Value *primCdr(Value *arg){
    consCellErrorChecks("Cdr", car(arg));
    return cdr(car(arg));
}

Value *primCddr(Value *arg){
    consCellErrorChecks("Cdr", car(arg));
    consCellErrorChecks("Cdr", cdr(car(arg)));

    return cdr(cdr(car(arg)));
}

Value *primCadr(Value *arg){
    consCellErrorChecks("Cdr", car(arg));
    Value *rest = cdr(car(arg));
    consCellErrorChecks("Car", rest);

    return car(rest);
}

Value *primCons(Value *args){
    checkArity(args, 2, "cons");
    return cons(car(args), car(cdr(args)));
}

Value *primDisplay(Value *args){
    //Error checking
    Value *result = makeNull();
    result->type = VOID_TYPE;

    display(args);
    return result;
}

Value *primNewline(Value *args){
    checkArity(args, 0, "newline");

    //error checking
    Value *result = makeNull();
    result->type = VOID_TYPE;

    printf("\n");
    return result;
}


Value *primMult(Value *args){
   // error checking on args, a list of inputs
   Value *cur = args;
   int product_i = 1;
   double product_d = 1;
   bool containsDoubles = false;
   while(!isNull(cur)){
        Value *num = car(cur);
        errorOnNumberChecks(num, args, "*");

        if(num->type == DOUBLE_TYPE){
            containsDoubles = true;
            product_d *= num->d;
        }else{
            product_i *= num->i;
        }

        cur = cdr(cur);
   }

    Value *result = makeNull();

    if(containsDoubles){
        result->type = DOUBLE_TYPE;
        result->d = product_i * product_d;
    } else{
        result->type = INT_TYPE;
        result->i = product_i;
    }

    return result;
}

Value *primDivide(Value *args){
   // error checking on args, a list of inputs


   Value *cur = args;
   double quotient = 1;
   
   if(isNull(args)){
        evaluationError("Arity Mismatch", args, " the expected number of arguments does not match the given number");
   }

    errorOnNumberChecks(car(args), args, "/");

   if(isNull(cdr(args))){
    goto DIVIDE;
   }

    if(car(cur)->type == INT_TYPE){
        quotient = car(cur)->i;
    }else{
        quotient = car(cur)->d;
    }

    cur = cdr(cur);

DIVIDE:
   while(!isNull(cur)){
        
        Value *num = car(cur);
        errorOnNumberChecks(num, args, "/");

        if(num->type == INT_TYPE){
            if(num->i == 0){
                evaluationError("/: division by zero", args, NULL);
            }
            quotient /= num->i;
        }else{
            if(num->d == 0.0){
                evaluationError("/: division by zero", args, NULL);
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


#include "primitive_functions.h"
#include "value.h"
#include "linkedlist.h"
#include <stdlib.h>

Value *primitiveAdd(Value *args) {
   // error checking on args, a list of inputs

   Value *cur = args;
   int sum_i = 0;
   double sum_d = 0;
   bool containsDoubles = false;
   while(!isNull(cur)){
        
        Value *num = car(cur);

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

Value *primIsNull(Value *arg){
    //ERROR CHECK, so cool
    Value *result = makeNull();
    result->type = BOOL_TYPE;
    result->b = false;

    if(isNull(arg)){
        result->b = true;
    }
    
    return result;

}


Value *primCar(Value *arg){
    //Error checking

    return car(arg);
}

Value *primCdr(Value *arg){
    //Error Checking

    return cdr(arg);
}

Value *primCons(Value *args){
    //Error Checking
    
    return cons(car(args), cdr(args)); 
}




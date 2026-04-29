#include "value.h"

#ifndef PRIMITIVE_FUNCTIONS_H
#define PRIMITIVE_FUNCTIONS_H

Value *primitiveAdd(Value *args);
Value *primCons(Value *args);
Value *primCdr(Value *arg);
Value *primIsNull(Value *arg);
Value *primCar(Value *arg);

#endif

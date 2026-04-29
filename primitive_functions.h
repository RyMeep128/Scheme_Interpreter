#ifndef PRIMITIVE_FUNCTIONS_H
#define PRIMITIVE_FUNCTIONS_H

#include "value.h"

Value *primitiveAdd(Value *args);
Value *primitiveSub(Value *args);
Value *primMult(Value *args);
Value *primDivide(Value *args);

Value *primIsNull(Value *arg);

Value *primCar(Value *arg);
Value *primCaar(Value *arg);

Value *primCdr(Value *arg);
Value *primCddr(Value *arg);

Value *primCadr(Value *arg);

Value *primCons(Value *args);
Value *primDisplay(Value *args);
Value *primNewline(Value *args);

#endif

#ifndef PRIMITIVE_FUNCTIONS_H
#define PRIMITIVE_FUNCTIONS_H

#include "value.h"

Value *primitiveAdd(Value *args);
Value *primitiveSub(Value *args);
Value *primMult(Value *args);
Value *primDivide(Value *args);

Value *primEqual(Value *args);
Value *primLessThan(Value *args);
Value *primGreaterThan(Value *args);
Value *primLessThanOrEqual(Value *args);
Value *primGreaterThanOrEqual(Value *args);
Value *primModulo(Value *args);

Value *primIsNull(Value *arg);
Value *primIsPair(Value *arg);

Value *primCar(Value *arg);
Value *primCaar(Value *arg);

Value *primCdr(Value *arg);
Value *primCddr(Value *arg);

Value *primCadr(Value *arg);

Value *primCons(Value *args);
Value *primDisplay(Value *args);
Value *primNewline(Value *args);
Value *primList(Value *args);

Value *primTrueEq(Value *args);
Value *primRecEq(Value *args);
Value *primZero(Value *args);
Value *primApply(Value *args);
Value *primProcedure(Value *args);
Value *primNumber(Value *args);

#endif

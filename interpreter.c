
#include "value.h"
#include "interpreter.h"
#include "stdlib.h"
#include "talloc.h"
#include "linkedlist.h"
#include <string.h>
#include <assert.h>


void interpret(Value *tree) {

}

void evaluationError(Value *expr){
   printf("\n\n---ERROR: Evaluation error in %s---\n\n", expr->s);
   texit(-1);
}

Value *lookupSymbol(Value *symb, Frame *frame){
   //While not at parent frame
      //while this frame is not null
         //do we have a binding?
   Frame *curFrame = frame;
   while(curFrame->parent != NULL){
      Value *curBindings = curFrame->bindings;
      while(!isNull(curBindings)){
         if(!strcmp(car(curBindings)->s, symb->s)){//Strcmp returns 0 if true
         //Leave for future us ;)
         switch(curBindings->type){
            case INT_TYPE:
               break;
            case BOOL_TYPE:
               break;
            case DOUBLE_TYPE:
               break;
            case STR_TYPE:
               break;
         }
            return curBindings;
         }
      }
   }
}

Value *evalIf(Value *args, Frame *frame){
   Value *test = eval(car(args), frame);
   Value *consquent = car(cdr(args));
   Value *alt = car((cdr(cdr(args))));


   if (test->type == BOOL_TYPE && test->b == false){
      return eval(alt, frame);
   } else {
      return eval(consquent, frame);
   }
}

Value *evalLet(Value *args, Frame *frame){
   Frame *newFrame = talloc(sizeof(Frame));
   newFrame->parent = frame;
}

Value *eval(Value *expr, Frame *frame) {
   assert(expr != NULL && "Error (eval): null pointer");
   Value *result = makeNull();

   switch (expr->type) {
      case INT_TYPE:
      case BOOL_TYPE:
      case DOUBLE_TYPE:
      case STR_TYPE:
         return expr;
         break;

      // ... more cases ...

      case SYMBOL_TYPE:
         return lookUpSymbol(expr, frame);
         break;
      case CONS_TYPE: {
         Value *first = car(expr);
         Value *args = cdr(expr);

         // Sanity and error checking on first...

         if (!strcmp(first->s, "if")) {
            result = evalIf(args, frame);
         }
         if (!strcmp(first->s, "quote")) {
            result = args;
         }
         if (!strcmp(first->s, "let")) {
            result = evalLet(args, frame);
         }
         // ... other special forms here ...

         else {
            // not a recognized special form
            evaluationError(expr);
         }
         break;
      }
    //   ...
   }
//    ...
   return result;

}

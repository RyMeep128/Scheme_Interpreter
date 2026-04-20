
#include "value.h"
#include "interpreter.h"
#include "stdlib.h"
#include "talloc.h"
#include "linkedlist.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>


void interpret(Value *tree) {
   //Make parent frame
   //Go through our entire parse tree
   Frame *supremeParentFrameOfUltimateProportions = talloc(sizeof(Frame));
   supremeParentFrameOfUltimateProportions->parent = NULL;
   supremeParentFrameOfUltimateProportions->bindings = NULL;

   Value *cur = reverse(tree);
   while(!isNull(cur)){
      Value *result = eval(car(cur),supremeParentFrameOfUltimateProportions);
      Value *value = cons(result,makeNull());
      display(value);
      cur = cdr(cur);
   }


}

void evaluationError(Value *expr){
   printf("\n\n---ERROR: Evaluation error in %s---\n\n", expr->s);
   texit(-1);
}

Value *lookUpSymbol(Value *symb, Frame *frame){
   //While not at parent frame
      //while this frame is not null
         //do we have a binding?
   Frame *curFrame = frame;
   while(curFrame->parent != NULL){
      Value *curBindings = curFrame->bindings;
      while(!isNull(curBindings)){
         
         if(!strcmp(car(car(curBindings))->s, symb->s)){//Strcmp returns 0 if true
            return cdr(car(curBindings));
         }
      }
      curFrame = curFrame->parent;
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

   Value *newBindings = makeNull();
   Value *curArg = car(args);
   while(!isNull(curArg)){
      Value *symb = car(car(curArg));
      Value *expr = cdr(car(curArg));

      Value *result = eval(expr, frame);
      Value *consCell = cons(symb, result);

      newBindings = cons(consCell, newBindings);

      curArg = cdr(curArg);
   }

   newFrame->bindings = newBindings;

   eval(cdr(args), newFrame);

   return newBindings;
}

Value *eval(Value *expr, Frame *frame) {
   assert(expr != NULL && "Error (eval): null pointer");
   Value *result = makeNull();

   switch (expr->type) {
      //atoms
      case INT_TYPE:
      case BOOL_TYPE:
      case DOUBLE_TYPE:
      case STR_TYPE:
         return expr;
         break;

      case SYMBOL_TYPE:
         return lookUpSymbol(expr, frame);
         break;
      //Special Forms
      case CONS_TYPE: {
         Value *first = car(expr);
         Value *args = cdr(expr);

         // Sanity and error checking on first...

         if (!strcmp(first->s, "if")) {
            result = evalIf(args, frame);
         }else
         if (!strcmp(first->s, "quote")) {
            result = args;
         }else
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
      default:
         printf("Apply or do something here, but we don't have that yet");
         return expr;
    //   ...
   }
//    ...
   return result;

}

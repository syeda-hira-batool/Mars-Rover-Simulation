#ifndef STACK_H
#define STACK_H

#include "Common.h"

// ============================================================================
//  STACK  (LIFO: last in, first out)  -  array version
// ============================================================================

class Stack {
	private:
	    int data[MAX_STACK];
	    int top;                                 
	public:
	    Stack() : top(0) {}
	    
	    bool empty() const {
			return top == 0;
		}
		
	    void push(int value) {
			if (top < MAX_STACK){
				data[top++] = value;	
			}  
		}
		
	    int  pop() {
			return data[--top];
		}       // take the LAST item that was pushed
};

#endif

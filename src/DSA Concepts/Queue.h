#ifndef QUEUE_H
#define QUEUE_H

#include "Common.h"

// ============================================================================
//  QUEUE  (FIFO: first in, first out)  -  array version
//  BFS puts every cell in the queue at most once, so MAX_CELLS slots are enough.
// ============================================================================

class Queue {
	private:
	    int data[MAX_CELLS];
	    int head, tail;   
		                       // head = next to leave, tail = next free slot
	public:
	    Queue() : head(0), tail(0) {}
	    bool empty() const { 
			return head == tail;
		}
		
	    void enqueue(int value) {
			if (tail < MAX_CELLS) data[tail++] = value;
		}
		
	    int  dequeue() {
			return data[head++];
		}  // take the item that waited the longest
};

#endif

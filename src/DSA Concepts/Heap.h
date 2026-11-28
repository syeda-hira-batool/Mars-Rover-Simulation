#ifndef HEAP_H
#define HEAP_H

#include "Common.h"

// ============================================================================
//  HEAP  (binary heap stored in an array)
//    parent of i = (i-1)/2     children of i = 2i+1 and 2i+2
//  A MIN heap keeps the SMALLEST key at index 0, a MAX heap the BIGGEST key.
//  Every item has a key (what we compare) and a value (extra data we carry).
// ============================================================================
struct HeapItem { int key; int value; };

class Heap {
	private:
	    HeapItem data[MAX_HEAP];
	    int  count;
	    bool isMax;                              // false = MIN heap, true = MAX heap
	
	    // Should a be closer to the root than b?
	    bool before(const HeapItem& a, const HeapItem& b) const {
	        return isMax ? a.key > b.key : a.key < b.key;
	    }
	    void swapItems(int i, int j) {
			HeapItem t = data[i];
			data[i] = data[j];
			data[j] = t;
		}

	public:
	    Heap(bool maxHeap = false) : count(0), isMax(maxHeap) {}
	    bool empty() const { 
			return count == 0;
		}
		
	    int  size()  const {
	 		return count;
		}
		
	    int  keyAt(int i) const {
			return data[i].key;
		}   // used to draw the heap
		
	    void clear() {
		 	count = 0;
		}
		
	    HeapItem peek() const {
			return data[0];
		}         // the root: min (or max) item
	
	    void push(int key, int value = 0) {
	        if (count >= MAX_HEAP) return;
	        int i = count++;
	        data[i].key = key;
	        data[i].value = value;
	        while (i > 0) {                               // "sift up": climb while better than parent
	            int parent = (i - 1) / 2;
	            if (!before(data[i], data[parent])) break;
	            swapItems(i, parent);
	            i = parent;
	        }
	    }
	
	    HeapItem pop() {     //heapyfi down                             // remove and return the root
	        HeapItem top = data[0];
	        data[0] = data[--count];                      // last item goes to the root...
	        int i = 0;
	        while (true) {                                // ..."sift down": fall while a child is better
	            int left = 2 * i + 1, right = 2 * i + 2, best = i;
	            if (left  < count && before(data[left],  data[best])){
	            	best = left;
				} 
	            if (right < count && before(data[right], data[best])){
	            	best = right;
				}
	            if (best == i) break;
	            swapItems(i, best);
	            i = best;
	        }
	        return top;
	    }
};

#endif

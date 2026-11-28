#ifndef EXPIRYQUEUE_H
#define EXPIRYQUEUE_H

#include "Common.h"

// ============================================================================
//  PRIORITY QUEUE built on a LINKED LIST.
//  Every node carries the sample number and its EXPIRY DATE (as yyyymmdd, so a
//  bigger number = a later date). The list is always kept sorted, so the sample
//  that expires FIRST is always at the head and pop() gives it back in O(1).
// ============================================================================

struct ExpiryNode {
    int number;
    int expiry;
    ExpiryNode* next;
    ExpiryNode(int n, int e) : number(n), expiry(e), next(nullptr) {}
};

class ExpiryQueue {
	public:
	    ExpiryNode* head;
	    ExpiryQueue() : head(nullptr) {}
	    ~ExpiryQueue() {
			clear();
		}
	
	    void clear() {
	        while (head) {
				ExpiryNode* old = head; 
				head = head->next;
				delete old;
			}
	    }
	
	    int size() const {
	        int n = 0;
	        for (ExpiryNode* cur = head; cur; cur = cur->next) n++;
	        return n;
	    }
	
	    // Insert at the right place so the list stays sorted by expiry date.
	    void push(int number, int expiry) {
	        ExpiryNode* node = new ExpiryNode(number, expiry);
	        if (!head || expiry < head->expiry) {                      // expires before everyone: new head
	            node->next = head;
	            head = node;
	            return;
	        }
	        ExpiryNode* cur = head;
	        while (cur->next && cur->next->expiry <= expiry) cur = cur->next;   // walk to the right place
	        node->next = cur->next;
	        cur->next = node;
	    }
	
	    // Remove the head (the sample that expires first). Returns false if empty.
	    bool pop(int& number, int& expiry) {
	        if (!head) return false;
	        ExpiryNode* old = head;
	        number = old->number;
	        expiry = old->expiry;
	        head = head->next;
	        delete old;
	        return true;
	    }
};

#endif

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Common.h"

// ============================================================================
//  HASH TABLE with CHAINING.
//  A hash function turns a key into a bucket number:   bucket = key % TABLE_SIZE.
//  Searching then only looks inside ONE bucket instead of every sample: O(1) on
//  average. Two keys can land in the same bucket (a "collision"); they are then
//  chained together in a small linked list.
// ============================================================================
const int TABLE_SIZE = 7;                                          // a prime number spreads keys well

struct HashNode {
    int key;                                                       // the sample number
    int index;                                                     // where the sample is stored in the samples[] array
    HashNode* next;
    HashNode(int k, int i) : key(k), index(i), next(nullptr) {}
};

class HashTable {
	public:
	    HashNode* bucket[TABLE_SIZE];
	
	    HashTable() {
			for (int i = 0; i < TABLE_SIZE; i++){
				bucket[i] = nullptr;	
			}  
		}
		
	    ~HashTable() { 
			clear();
		}
	
	    int hashOf(int key) const {
			return key % TABLE_SIZE;
		}         // the hash function
	
	    void clear() {
	        for (int i = 0; i < TABLE_SIZE; i++) {
	            while (bucket[i]) { HashNode* old = bucket[i]; bucket[i] = old->next; delete old; }
	        }
	    }
	
	    void insert(int key, int index) {
	        int b = hashOf(key);
	        HashNode* node = new HashNode(key, index);
	        node->next = bucket[b];                                    // put the new node at the front of the chain
	        bucket[b] = node;
	    }
	
	    // Returns the stored index, or -1 if the key is not in the table.
	    int find(int key) const {
	        for (HashNode* cur = bucket[hashOf(key)]; cur; cur = cur->next)
	            if (cur->key == key) return cur->index;
	        return -1;
	    }
};

#endif

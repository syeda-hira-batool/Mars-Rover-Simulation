#ifndef DISJOINTSET_H
#define DISJOINTSET_H

#include "Common.h"

// ============================================================================
//  DISJOINT SET (union-find): "are these two cells already connected?"
//  Every set is a tree; find() returns the root (the parent(leader) of the set.
// ============================================================================
class DisjointSet {
    int parent[MAX_CELLS];
	public:
	    DisjointSet() { for (int i = 0; i < MAX_CELLS; i++) parent[i] = i; }   // everyone alone in own set
	
	    int find(int x) {
	        while (parent[x] != x) {
	            parent[x] = parent[parent[x]];                         // shorten the chain (path compression)
	            x = parent[x];
	        }
	        return x;
	    }
	    
	    //can also be:  (through recursion)
	    	//int find(int x){
	    		//if(parent[x]==x){
	    				//return x;
	    		//}
	    		//return parent[x] = find(x)  ;path compression
	    		
	
	    // Join the sets of a and b. Returns false if they were already the same set.
	    bool join(int a, int b) {
	        a = find(a);
	        b = find(b);
	        if (a == b){
	        	return false;	
			} 
	        parent[a] = b;
	        return true;
	    }
};

#endif

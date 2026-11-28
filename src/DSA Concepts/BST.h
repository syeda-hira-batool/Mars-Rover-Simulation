#ifndef BST_H
#define BST_H

#include "TreeNode.h"

// ---- BST: smaller keys go LEFT, bigger keys go RIGHT. No balancing at all. ---
class BST {
	
	private:
	    TreeNode* insertNode(TreeNode* node, int key) {
	    	
	        if (!node){
			 return new TreeNode(key);
			}                       // found the empty spot
	        if (key < node->key){
	        	node->left  = insertNode(node->left, key);
			}      
	        else if (key > node->key){
	        	node->right = insertNode(node->right, key);	
			} 
	        return node;                                               // equal key: ignore duplicates
	    }
	    
	public:
	    TreeNode* root;
	    BST() : root(nullptr) {}
	    
	    ~BST() { 
			clear();
		}
		
	    void clear() {
		 	freeTree(root); 
			root = nullptr;
		}
		
	    void insert(int key) { 
			root = insertNode(root, key);
		}
};


#endif

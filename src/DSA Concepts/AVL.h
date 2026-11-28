#ifndef AVL_H
#define AVL_H

#include "TreeNode.h"
#include "BST.h"

// ---- AVL: a BST that rotates itself so that the left and right sides of every
//      node differ in height by at most 1.  ------------------------------------
class AVL {
	
	private:
		
	    int h(TreeNode* n) {
			 return n ? n->height : 0;
		}
		
	    void updateHeight(TreeNode* n) { 
			n->height = 1 + bigger(h(n->left), h(n->right));
		}
	
	    //  Right rotation: the LEFT child x moves up and y becomes the right child of x.
	    //  The subtree B (between x and y) changes its parent from x to y.
	    //  The left rotation is the mirror image.
	    //
	    //   before:  y(x(A, B), C)          after:  x(A, y(B, C))
	    
	    TreeNode* rotateRight(TreeNode* y) {
	        TreeNode* x = y->left;
	        y->left = x->right;
	        x->right = y;
	        updateHeight(y);
	        updateHeight(x);
	        rotations++;
	        return x;                                                  // x is the new top
	    }
	    
	    TreeNode* rotateLeft(TreeNode* x) {
	        TreeNode* y = x->right;
	        x->right = y->left;
	        y->left = x;
	        updateHeight(x);
	        updateHeight(y);
	        rotations++;
	        return y;                                           // y is the new top
	    }
	
	    TreeNode* insertNode(TreeNode* node, int key) {
	        // 1) normal BST insertion
	        if (!node){
	        	return new TreeNode(key);
			}
	        if (key < node->key){
	        	node->left  = insertNode(node->left, key);
			}      
	        else if (key > node->key){
	        	node->right = insertNode(node->right, key);
			} 
	        else{
	        	return node;
			} 
			
	        // 2) update the height and check the balance
	        updateHeight(node);
	        int balance = h(node->left) - h(node->right);              // > 1: too heavy on the left
	
	        // 3) fix the 4 possible imbalances
	        if (balance > 1 && key < node->left->key){
	        	return rotateRight(node);  
			}        // left-left
	        if (balance < -1 && key > node->right->key){
	        	return rotateLeft(node); 
			}         // right-right
	        if (balance > 1 && key > node->left->key) {                                  // left-right
	            node->left = rotateLeft(node->left);
	            return rotateRight(node);
	        }
	        if (balance < -1 && key < node->right->key) {                                // right-left
	            node->right = rotateRight(node->right);
	            return rotateLeft(node);
	        }
	        return node;
	    }
	    
	public:
	    TreeNode* root;
	    int rotations;                                                 // how many rotations were needed
	    AVL() : root(nullptr), rotations(0) {}
	    ~AVL() {
			clear();
		}
		
	    void clear() { 
			freeTree(root); 
			root = nullptr; 
			rotations = 0; 
		}
		
	    void insert(int key) {
			 root = insertNode(root, key);
		}
};

// Pass every key of a BST through an AVL tree. We visit the BST in PREORDER
// (parent first), so the AVL receives the keys in the same order as the BST did.
inline void passThroughAVL(TreeNode* bstNode, AVL& avl) {
    if (!bstNode) return;
    avl.insert(bstNode->key);
    passThroughAVL(bstNode->left, avl);
    passThroughAVL(bstNode->right, avl);
}

#endif

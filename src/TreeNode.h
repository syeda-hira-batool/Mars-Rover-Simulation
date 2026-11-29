#ifndef TREENODE_H
#define TREENODE_H

#include "Common.h"

// ============================================================================
//  TREES.  BST and AVL share the same node.
// ============================================================================
struct TreeNode {
    int key;
    int height;                                       // only the AVL tree keeps this up to date
    TreeNode* left;
    TreeNode* right;
    TreeNode(int k) : key(k), height(1), left(nullptr), right(nullptr) {}
};

inline int treeSize(TreeNode* n)   {  //no of nodes
	return n ? 1 + treeSize(n->left) + treeSize(n->right) : 0;
}

inline int treeHeight(TreeNode* n) {
	return n ? 1 + bigger(treeHeight(n->left), treeHeight(n->right)) : 0;
}

inline void freeTree(TreeNode* n) {
    if (!n) return;
    freeTree(n->left);
    freeTree(n->right);
    delete n;
}

#endif

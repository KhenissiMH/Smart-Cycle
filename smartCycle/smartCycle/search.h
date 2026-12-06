#ifndef SEARCH_H
#define SEARCH_H

#include "common.h"

extern TreeNode* createTreeNode(Waste w);
extern TreeNode* insertBST(TreeNode* root, Waste w);
extern TreeNode* transformQueueToTree(QueueNode* Q);
extern TreeNode* buildRegistryTree(const CenterRegistry* registry);
extern TreeNode* searchByWasteId(TreeNode* root, int waste_id);
extern TreeNode* searchByWasteType(TreeNode* root, char* type);
extern void searchAllByWasteType(TreeNode* root, const char* type, int* matchCount);
extern void sort_by_weight(const CenterRegistry* registry);
extern void sort_by_score(const CenterRegistry* registry);
extern void freeTree(TreeNode* root);

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "search.h"

TreeNode* createTreeNode(Waste w) {
    TreeNode* node = (TreeNode*)malloc(sizeof(TreeNode));
    if (node == NULL) {
        return NULL;
    }
    node->data = w;
    node->left = NULL;
    node->right = NULL;
    return node;
}

TreeNode* insertBST(TreeNode* root, Waste w) {
    if (root == NULL) {
        return createTreeNode(w);
    }
    if (w.id < root->data.id) {
        root->left = insertBST(root->left, w);
    } else if (w.id > root->data.id) {
        root->right = insertBST(root->right, w);
    }
    return root;
}

TreeNode* transformQueueToTree(QueueNode* Q) {
    TreeNode* root = NULL;
    QueueNode* current = Q;

    while (current != NULL) {
        root = insertBST(root, current->val);
        current = current->suiv;
    }
    return root;
}

TreeNode* buildRegistryTree(const CenterRegistry* registry) {
    if (registry == NULL) {
        return NULL;
    }
    TreeNode* root = NULL;
    for (int i = 0; i < registry->count; i++) {
        root = insertBST(root, registry->items[i]);
    }
    return root;
}

TreeNode* searchByWasteId(TreeNode* root, int waste_id) {
    if (root == NULL || root->data.id == waste_id) {
        return root;
    }
    if (waste_id < root->data.id) {
        return searchByWasteId(root->left, waste_id);
    }
    return searchByWasteId(root->right, waste_id);
}

TreeNode* searchByWasteType(TreeNode* root, char* type) {
    if (root == NULL || type == NULL) {
        return NULL;
    }
    if (strcmp(root->data.type, type) == 0) {
        return root;
    }
    TreeNode* leftMatch = searchByWasteType(root->left, type);
    if (leftMatch != NULL) {
        return leftMatch;
    }
    return searchByWasteType(root->right, type);
}

void searchAllByWasteType(TreeNode* root, const char* type, int* matchCount) {
    if (root == NULL || type == NULL) {
        return;
    }
    searchAllByWasteType(root->left, type, matchCount);
    if (strcmp(root->data.type, type) == 0) {
        printf("  ID: %-3d | Weight: %6.2f kg | Type: %-10s | Toxic: %2d/10 | Status: %-15s\n",
               root->data.id, root->data.weight, root->data.type,
               root->data.toxic_score, root->data.status);
        if (matchCount != NULL) {
            (*matchCount)++;
        }
    }
    searchAllByWasteType(root->right, type, matchCount);
}

void sort_by_weight(const CenterRegistry* registry) {
    if (registry == NULL || registry->count == 0) {
        printf("  No records to sort.\n");
        return;
    }
    Waste copy[MAX_DELIVERIES];
    int n = registry->count;
    for (int i = 0; i < n; i++) {
        copy[i] = registry->items[i];
    }
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (copy[j].weight < copy[j + 1].weight) {
                Waste tmp = copy[j];
                copy[j] = copy[j + 1];
                copy[j + 1] = tmp;
            }
        }
    }
    printf("\n=== DELIVERIES SORTED BY WEIGHT (DESCENDING) ===\n");
    for (int i = 0; i < n; i++) {
        printf("  ID: %-3d | Weight: %6.2f kg | Type: %-10s | Toxic: %2d/10 | Status: %-15s\n",
               copy[i].id, copy[i].weight, copy[i].type,
               copy[i].toxic_score, copy[i].status);
    }
}

void sort_by_score(const CenterRegistry* registry) {
    if (registry == NULL || registry->count == 0) {
        printf("  No records to sort.\n");
        return;
    }
    Waste copy[MAX_DELIVERIES];
    int n = registry->count;
    for (int i = 0; i < n; i++) {
        copy[i] = registry->items[i];
    }
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (copy[j].toxic_score < copy[j + 1].toxic_score) {
                Waste tmp = copy[j];
                copy[j] = copy[j + 1];
                copy[j + 1] = tmp;
            }
        }
    }
    printf("\n=== DELIVERIES SORTED BY TOXIC SCORE (DESCENDING) ===\n");
    for (int i = 0; i < n; i++) {
        printf("  ID: %-3d | Toxic: %2d/10 | Weight: %6.2f kg | Type: %-10s | Status: %-15s\n",
               copy[i].id, copy[i].toxic_score, copy[i].weight,
               copy[i].type, copy[i].status);
    }
}

void freeTree(TreeNode* root) {
    if (root == NULL) {
        return;
    }
    freeTree(root->left);
    freeTree(root->right);
    free(root);
}

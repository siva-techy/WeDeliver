/* search.c — Binary Search Tree for tracking number lookup */
#include "parcel.h"

/* ── BST operations ── */

static BSTNode *createBSTNode(Parcel *p) {
    BSTNode *node = (BSTNode *)malloc(sizeof(BSTNode));
    if (!node) return NULL;
    strncpy(node->trackingID, p->trackingID, MAX_FIELD - 1);
    node->data = *p;
    node->left = NULL;
    node->right = NULL;
    return node;
}

static BSTNode *bstInsert(BSTNode *root, Parcel *p) {
    if (!root) return createBSTNode(p);
    long id = atol(p->trackingID);
    long rootID = atol(root->trackingID);
    if (id < rootID)
        root->left = bstInsert(root->left, p);
    else if (id > rootID)
        root->right = bstInsert(root->right, p);
    return root;
}

static BSTNode *bstSearch(BSTNode *root, const char *trackingID) {
    if (!root) return NULL;
    long id = atol(trackingID);
    long rootID = atol(root->trackingID);
    if (id == rootID) return root;
    if (id < rootID) return bstSearch(root->left, trackingID);
    return bstSearch(root->right, trackingID);
}

static void freeBST(BSTNode *root) {
    if (!root) return;
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

/* Build BST from all parcels, search, return copy */
Parcel *searchParcelByID(const char *trackingID) {
    ParcelNode *list = loadAllParcels();
    if (!list) return NULL;

    /* Build BST */
    BSTNode *root = NULL;
    ParcelNode *cur = list;
    while (cur) {
        root = bstInsert(root, &cur->data);
        cur = cur->next;
    }

    /* Search BST */
    BSTNode *found = bstSearch(root, trackingID);
    Parcel *result = NULL;
    if (found) {
        result = (Parcel *)malloc(sizeof(Parcel));
        if (result) *result = found->data;
    }

    freeBST(root);
    freeParcelList(list);
    return result;
}

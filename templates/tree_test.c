#include<stdio.h>
#include<stdlib.h>

struct node {
	int data;
	struct node *left,*right;
};

struct node* insert(struct node* root,int val){
		if (root==NULL){
			struct node *newnode=(struct node*)malloc(sizeof(struct node));
			newnode->data=val;
			newnode->left=newnode->right=NULL;
			return newnode;
		}
		else if(val<root->data){
			root->left=insert(root->left,val);
		}
		else if(val>root->data){
			root->right=insert(root->right,val);
		}
		return root;
}

void search(struct node* root,int val){
	if(root==NULL) return 0;
	else if(val==root->data) return 1;
	else if(val<root->data) return search(root->left,val);
	else if(val>root->data) return search(root->right,val);
}

void preorder(struct node* root){
	if(root!=NULL){
		printf("%d ",root->data);
		preorder(root->left);
		preorder(root->right);
	}
}

void inorder(struct node* root){
	if(root!=NULL){
		inorder(root->left);
		printf("%d ",root->data);
		inorder(root->right);
	}
}

void postorder(struct node* root){
	if(root!=NULL){
		postorder(root->left);
		postorder(root->right);
		printf("%d ",root->data);
	}
}
int main(){
	struct node *root=NULL;
	root=insert(root,20);
	root=insert(root,47);
	root=insert(root,15);
	root=insert(root,12);
	root=insert(root,25);
	postorder(root);
}

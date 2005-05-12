/* ndk - [ binaryTree.c ]
 *
 * Routines for maintaining a balanced tree of items
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <binaryTree.h>

struct _BTreeNode {
	struct _BTreeNode *left, *right;
	void *data;
	int weight;
};

typedef struct _BTreeNode *BTreeNode;

struct _BinaryTree
{
	BTreeNode root;
	uint32 averagePathLength;
	BinaryTreeComparator comparator;
	uint32 length;
};

struct _BinaryTreeIterator
{
	BinaryTree tree;
	BTreeNode current;
};

BTreeNode _rotateLeft(BTreeNode fulcrum);
BTreeNode _rotateRight(BTreeNode fulcrum);
int _calcWeight(BTreeNode node);
ErrorCode _binaryTreeRemove(BinaryTree bTree, void *key, Boolean isKey);
BTreeNode _findLeafNode(BTreeNode node, BTreeNode parent, BTreeNode item, BinaryTreeComparator comparator);
void _computeAveragePathLength(BinaryTree bTree);
void _computeDepths(BTreeNode node, uint32 *depth, uint32 *sum, uint32 *numNodes);

ErrorCode binaryTreeCreate(BinaryTree *bTree, BinaryTreeComparator comparator)
{
	BinaryTree tree = (BinaryTree)malloc(sizeof(struct _BinaryTree));

	tree->root = NULL;
	tree->averagePathLength = 0;
	tree->comparator = comparator;
	tree->length = 0;

	*bTree = tree;

	return ErrorNoError;
}

ErrorCode binaryTreeDestroy(BinaryTree *bTree)
{
	free(*bTree);

	return ErrorNoError;
}

ErrorCode binaryTreeAdd(BinaryTree bTree, void *data)
{
	BTreeNode node = (BTreeNode)malloc(sizeof(struct _BTreeNode));

	node->left = NULL;
	node->right = NULL;
	node->weight = 2;		// two null children equate to a weight of 2

	if(bTree->root == NULL)
	{
		bTree->root = node;
	}
	else
	{
		BTreeNode leafNode = _findLeafNode(bTree->root, bTree->root, node, bTree->comparator);

		if(bTree->comparator(False, node->data, leafNode->data) < 0)
		{
			leafNode->left = node;
		}
		else
		{
			leafNode->right = node;
		}
	}
	bTree->length++;

	return ErrorNotSupported;
}

ErrorCode binaryTreeRemove(BinaryTree bTree, void *data)
{
	return _binaryTreeRemove(bTree, data, False);
}

ErrorCode binaryTreeRemoveByKey(BinaryTree bTree, void *key)
{
	return _binaryTreeRemove(bTree, key, True);
}

/**
 * Find a specific item in the tree
 */
ErrorCode binaryTreeFind(BinaryTree bTree, void *key, void **data)
{
	BTreeNode currentItem;
	int8 comparison;
	ErrorCode err = ErrorNoError;

	currentItem = bTree->root;

	// find the item we want to delete and store it in currentItem
	while( currentItem && ((comparison = bTree->comparator(True, key, currentItem->data) ) != 0) )
	{
		if(comparison < 0)
		{
			currentItem = currentItem->left;
		}
		else
		{
			currentItem = currentItem->right;
		}
	}

	if(currentItem)
	{
		*data = currentItem->data;
	}
	else
	{
		*data = NULL;
		err = ErrorNotFound;
	}

	return err;
}

ErrorCode binaryTreeGetLength(BinaryTree bTree, uint32 *length)
{
	*length = bTree->length;

	return ErrorNoError;
}

ErrorCode binaryTreeGetFirst(BinaryTree bTree, void **data)
{
	return ErrorNotSupported;
}

ErrorCode binaryTreeGetLast(BinaryTree bTree, void **data)
{
	return ErrorNotSupported;
}

ErrorCode binaryTreeIteratorCreate(BinaryTreeIterator *bti, BinaryTree bTree)
{
	return ErrorNotSupported;
}

ErrorCode binaryTreeIteratorReset(BinaryTreeIterator bti)
{
	return ErrorNotSupported;
}

ErrorCode binaryTreeIteratorGetNext(BinaryTreeIterator bti, void **data)
{
	return ErrorNotSupported;
}

ErrorCode binaryTreeIteratorGetPrevious(BinaryTreeIterator bti, void **data)
{
	return ErrorNotSupported;
}

ErrorCode binaryTreeIteratorDestroy(BinaryTreeIterator *bti)
{
	return ErrorNotSupported;
}


// private functions

// TODO: evaluate the purpose of temp -- eiffel appears to pass by value as well...
BTreeNode _rotateLeft(BTreeNode fulcrum)
{
	BTreeNode temp, newRoot;

	temp = fulcrum;
	newRoot = fulcrum->right;
	temp->right = newRoot->left;
	newRoot->left = temp;
	newRoot->weight = temp->weight;
	temp->weight = (_calcWeight(temp->left) + _calcWeight(temp->right));

	return newRoot;
}

BTreeNode _rotateRight(BTreeNode fulcrum)
{
	BTreeNode temp, newRoot;

	temp = fulcrum;
	newRoot = fulcrum->left;
	temp->left = newRoot->right;
	newRoot->right = temp;
	newRoot->weight = temp->weight;
	temp->weight = (_calcWeight(temp->right) + _calcWeight(temp->left));

	return newRoot;
}

int _calcWeight(BTreeNode node)
{
	int weight;

	if(node == NULL)
	{
		weight = 1;
	}
	else
	{
		weight = node->weight;
	}

	return weight;
}

/**
 * TODO: check over this entire code block!!!
 */
ErrorCode _binaryTreeRemove(BinaryTree bTree, void *data, Boolean isKey)
{
	BTreeNode parent, previous, currentItem, replace, replaceLeft;
	int8 comparison;

	previous = NULL;
	currentItem = bTree->root;

	// find the item we want to delete and store it in currentItem
	while( (comparison = bTree->comparator(isKey, data, currentItem->data) ) != 0)
	{
		previous = currentItem;

		if(comparison < 0)
		{
			currentItem = currentItem->left;
		}
		else
		{
			currentItem = currentItem->right;
		}
	}

	if(currentItem->left == NULL)
	{
		replace = currentItem->right;
	}
	else if(currentItem->right == NULL)
	{
		replace = currentItem->left;
	}
	else
	{
		// if the new being removed has both a right and a left link, replace the
		// node to be removed with it's in-order successor (which can never have
		// more then one child)

		// find the in-order successor...
		parent = currentItem;
		replace = currentItem->right;
		replaceLeft = replace->left;
		while(replaceLeft != NULL)
		{
			parent = replace;
			replace = replaceLeft;
			replaceLeft = replace->left;
		}

		// and perform the actual replacement
		if(parent != currentItem)
		{
			parent->left = replace->right;
			replace->right = currentItem->right;
		}

		replace->left = currentItem->left;
	}

	if(previous == NULL)
	{
		bTree->root = replace;
	}
	else
	{
		if(currentItem == previous->left)
		{
			previous->left = replace;
		}
		else
		{
			previous->right = replace;
		}
	}

	bTree->length--;

	return ErrorNoError;
}

BTreeNode _findLeafNode(BTreeNode node, BTreeNode parent, BTreeNode item, BinaryTreeComparator comparator)
{
	BTreeNode leafNode = NULL;

	if(node != NULL)
	{
		if(comparator(False, item, node) < 0)
		{
			leafNode = _findLeafNode(node->left, node, item, comparator);
		}
		else if(comparator(False, item, node) > 0)
		{
			leafNode = _findLeafNode(node->right, node, item, comparator);
		}
		else
		{
			printf("This item already exists in the btree!\n");
			assert(-1);
		}
	}
	else
	{
		leafNode = parent;
	}

	return leafNode;
}

void _computeAveragePathLength(BinaryTree bTree)
{
	uint32 depth = 1, sum = 0, numNodes = 0;

	_computeDepths(bTree->root, &depth, &sum, &numNodes);

	// note, technically this is a floating point number, but... I hate floating
	// point, so I'll keep it in a form of fixed point
	bTree->averagePathLength = (sum * 256) / numNodes;
}

void _computeDepths(BTreeNode node, uint32 *depth, uint32 *sum, uint32 *numNodes)
{
	if(node != NULL)
	{
		*sum += *depth;
		(*numNodes)++;
		(*depth)++;

		_computeDepths(node->left, depth, sum, numNodes);
		_computeDepths(node->right, depth, sum, numNodes);
	}
}

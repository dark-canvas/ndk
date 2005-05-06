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
};

typedef struct _BTreeNode *BTreeNode;

struct _BinaryTree
{
	BTreeNode root;
	uint32 averagePathLength;
	BinaryTreeComparator comparator;
};

struct _BinaryTreeIterator
{
	BinaryTree tree;
	BTreeNode current;
};

BTreeNode findLeafNode(BTreeNode node, BTreeNode parent, BTreeNode item, BinaryTreeComparator comparator);
void computeAveragePathLength(BinaryTree bTree);
void computeDepths(BTreeNode node, uint32 *depth, uint32 *sum, uint32 *numNodes);

ErrorCode binaryTreeCreate(BinaryTree *bTree, BinaryTreeComparator comparator)
{
	BinaryTree tree = (BinaryTree)malloc(sizeof(struct _BinaryTree));

	tree->root = NULL;
	tree->averagePathLength = 0;
	tree->comparator = comparator;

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

	if(bTree->root == NULL)
	{
		bTree->root = node;
	}
	else
	{
		BTreeNode leafNode = findLeafNode(bTree->root, bTree->root, node, bTree->comparator);

		if(bTree->comparator(False, node, leafNode) < 0)
		{
			leafNode->left = node;
		}
		else
		{
			leafNode->right = node;
		}
	}

	return ErrorNotSupported;
}

ErrorCode binaryTreeRemove(BinaryTree bTree, void *data)
{
	return ErrorNotSupported;
}

ErrorCode binaryTreeGetLength(BinaryTree bTree, uint32 *length)
{
	return ErrorNotSupported;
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
BTreeNode findLeafNode(BTreeNode node, BTreeNode parent, BTreeNode item, BinaryTreeComparator comparator)
{
	BTreeNode leafNode = NULL;

	if(node != NULL)
	{
		if(comparator(False, item, node) < 0)
		{
			leafNode = findLeafNode(node->left, node, item, comparator);
		}
		else if(comparator(False, item, node) > 0)
		{
			leafNode = findLeafNode(node->right, node, item, comparator);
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

void computeAveragePathLength(BinaryTree bTree)
{
	uint32 depth = 1, sum = 0, numNodes = 0;

	computeDepths(bTree->root, &depth, &sum, &numNodes);

	// note, technically this is a floating point number, but... I hate floating
	// point, so I'll keep it in a form of fixed point
	bTree->averagePathLength = (sum * 256) / numNodes;
}

void computeDepths(BTreeNode node, uint32 *depth, uint32 *sum, uint32 *numNodes)
{
	if(node != NULL)
	{
		*sum += *depth;
		(*numNodes)++;
		(*depth)++;

		computeDepths(node->left, depth, sum, numNodes);
		computeDepths(node->right, depth, sum, numNodes);
	}
}

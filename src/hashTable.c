/* ndk - [ hashTable.c ]
 *
 * Routines for maintaining a generic hash table
 *
 * (c)2005 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <hashTable.h>

static uint32 hashTableDefaultFunc(void *key, uint32 keySize);

static uint32 hashTableDefaultFunc(void *key, uint32 keySize)
{
	return 0;
}

ErrorCode hashTableCreate(HashTable *table, uint32 size, HashFunction hashFunction)
{
	ErrorCode err = ErrorNotImplemented;
	
	if(size == 0)
	{
		size = HashTableDefaultSize;
	}
	
	if(hashFunction == NULL)
	{
		hashFunction = hashTableDefaultFunc;
	}
	
	return err;
}

ErrorCode hashTableAdd(HashTable table, void *key, uint32 keySize, Pointer object)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode hashTableAddString(HashTable table, String key, Pointer object)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode hashTableGet(HashTable table, void *key, uint32 keySize, Pointer *object)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode hashTableGetString(HashTable table, String key, Pointer *object)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode hashTableDestroy(HashTable *table)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

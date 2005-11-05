/* ndk - [ hashTable.c ]
 *
 * Routines for maintaining a generic hash table
 *
 * (c)2005 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <hashTable.h>
#include <list.h>

struct _HashTable
{
	List *table;
	uint32 tableSize;
	uint32 numItems;
	HashFunction hashFunction;
};

static uint32 hashTableDefaultFunc(void *key, uint32 keySize);

static uint32 hashTableDefaultFunc(void *key, uint32 keySize)
{
	return 0;
}

ErrorCode hashTableCreate(HashTable *table, uint32 size, HashFunction hashFunction)
{
	ErrorCode err = ErrorNoError;
	HashTable tbl = malloc(sizeof(struct _HashTable));
	
	if(size == 0)
	{
		size = HashTableDefaultSize;
	}
	
	if(hashFunction == NULL)
	{
		hashFunction = hashTableDefaultFunc;
	}
	
	if(tbl)
	{
		tbl->tableSize = size;
		tbl->numItems = 0;
		tbl->hashFunction = hashFunction;
		
		/* create pointers for each of the linked lists that will serve as 
		 * hashtable indices, and null them out, for now
		 */
		tbl->table = (List*)malloc(tbl->tableSize * sizeof(List));
		memset(tbl->table, 0, tbl->tableSize *sizeof(List));
		
		*table = tbl;
	}
	else
	{
		*table = NULL;
		err = ErrorOutOfMemory;
	}
	
	return err;
}

ErrorCode hashTableAdd(HashTable table, void *key, uint32 keySize, Pointer object)
{
	ErrorCode err = ErrorNoError;
	uint32 hash, tableIndex;
	
	if(table)
	{
		hash = table->hashFunction(key, keySize);
		tableIndex = hash % table->tableSize;
		
		if(table->table[tableIndex] == 0)
		{
			listCreate(&table->table[tableIndex]);
		}
		
		listAddBack(table->table[tableIndex], object);
	}
	else
	{
		err = ErrorBadObject;
	}
	
	return err;
}

ErrorCode hashTableAddString(HashTable table, String key, Pointer object)
{
	ErrorCode err;
	
	err = hashTableAdd(table, key, strlen(key), object);
		
	return err;
}

ErrorCode hashTableGet(HashTable table, void *key, uint32 keySize, Pointer *object)
{
	ErrorCode err = ErrorNoError;
	uint32 hash, tableIndex;
	
	if(table)
	{
		hash = table->hashFunction(key, keySize);
		tableIndex = hash % table->tableSize;
		
		if(table->table[tableIndex] == 0)
		{
			err = ErrorNotFound;
		}
		else
		{
			/* search through the list at table->table[tableIndex] until the specified key is found */
			// TODO:
		}
	}
	else
	{
		err = ErrorBadObject;
	}
	
	return err;
}

ErrorCode hashTableGetString(HashTable table, String key, Pointer *object)
{
	ErrorCode err;
	
	err = hashTableGet(table, key, strlen(key), object);
	
	return err;
}

ErrorCode hashTableDestroy(HashTable *table)
{
	ErrorCode err = ErrorNoError;
	uint32 i;
	
	for(i = 0; i < (*table)->tableSize; i++)
	{
		if((*table)->table[i])
		{
			/* TODO: loop through the list and destroy everything in it? */
			listDestroy(&(*table)->table[i]);
		}
	}
	
	free(*table);
	*table = NULL;
	
	return err;
}

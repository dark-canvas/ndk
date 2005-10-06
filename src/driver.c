/* ndk - [ driver.c ]
 *
 * Interface for creating and using drivers
 *
 * (c)2005 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <driver.h>

/** hierarchy of DriverItem's from driver.* */
static List driverRoot = NULL;
static ListIterator driverRootIterator = NULL;
static List driverCollection = NULL;
static ListIterator driverCollectionIterator = NULL;
static struct _DriverContext rootContext;

static ErrorCode _driverManagerAdd(List children, DriverItem item);
static Boolean _driverManagerListComparator(Pointer key, Pointer data);
static ErrorCode _driverManagerShowTree(DriverItem item, uint32 level);

ErrorCode driverItemCreate(DriverItem *dItem, String name, uint32 numParams,
                           DriverParam *params, DriverItemQueryFunction func)
{
	DriverItem di = (DriverItem)malloc(sizeof( struct _DriverItem ) );
	ErrorCode err = ErrorNoError;

	if(di)
	{
		di->type = 0;	// ???
		di->name = name;
		di->numParams = numParams;
		di->params = params;
		listCreate(&di->subItems);
		listIteratorCreate(&di->subItemsIterator, di->subItems);
		di->func = func;
	}
	else
	{
		err = ErrorOutOfMemory;
	}

	*dItem = di;
	return err;
}

ErrorCode driverItemAdd(DriverItem root, DriverItem child)
{
	ErrorCode err = ErrorNoError;

	if(root)
	{
		if(child)
		{
			listAddFront(root->subItems, child);
		}
		else
		{
			err = ErrorBadParam;
		}
	}
	else
	{
		err = ErrorBadObject;
	}

	return err;
}

ErrorCode driverCreate(Driver *driver, DriverItem root)
{
	ErrorCode err = ErrorNoError;
	Driver drv = (Driver)malloc(sizeof( struct _Driver ) );

	if(driver)
	{
		drv->rootItem = root;
	}
	else
	{
		err = ErrorBadObject;
	}

	*driver = drv;
	return err;
}

ErrorCode driverCreateFromObject(Driver *driver, Object object)
{
	ErrorCode err = ErrorNoError;
	ObjectSymbol symbol;
	Driver drv = (Driver)malloc(sizeof( struct _Driver ) );

	if(driver)
	{
		drv->rootItem = NULL;

		if(object)
		{
			if(objectParserGetExportByName(object, "driverInit", &symbol) == ErrorNoError)
			{
				/**
				 * TODO: execute symbol
				 * driverInit(drv);
				 */
				if(objectParserGetExportByName(object, "driverFinal", &symbol) == ErrorNoError)
				{
					/** TODO: store finalize function? */
				}
			}
		}
		else
		{
			err = ErrorBadParam;
		}
	}
	else
	{
		err = ErrorBadObject;
	}

	*driver = drv;
	return err;
}

ErrorCode driverDestroy(Driver *driver)
{
	ErrorCode err = ErrorNoError;

	if(driver)
	{
		free(*driver);
		*driver = NULL;
	}
	else
	{
		err = ErrorBadObject;
	}

	return err;
}

ErrorCode driverManagerInit(void)
{
	listCreate(&driverRoot);
	listCreate(&driverCollection);

	listIteratorCreate(&driverRootIterator, driverRoot);
	listIteratorCreate(&driverCollectionIterator, driverCollection);
}

ErrorCode driverManagerFinal(void)
{
	/** TODO: destroy all drivers first */
	listDestroy(&driverRoot);
	listDestroy(&driverCollection);
}

ErrorCode driverManagerAdd(Driver driver)
{
	ErrorCode err = ErrorNoError;
	uint32 size;

	if(driver && driver->rootItem)
	{
		// add driver->rootItem to driverRoot (ensure not to duplicate DriverItem's)
		listGetLength(driverRoot, &size);
		if(size == 0)
		{
			listAddBack(driverRoot, driver->rootItem);
		}
		else
		{
			err = _driverManagerAdd(driverRoot, driver->rootItem);
		}

		listAddFront(driverCollection, driver);
	}
	else
	{
		err = ErrorBadObject;
	}

	return err;
}

ErrorCode _driverManagerAdd(List children, DriverItem item)
{
	ErrorCode err = ErrorNoError;
	DriverItem match, subItem;

	if(item)
	{
		// does this item already exist?
		if(listFind(children, _driverManagerListComparator, item->name, (Pointer*)&match) == ErrorNoError)
		{
			/* if so, compare.  They should be the same, otherwise
			* return an error -- TODO
			*/

			/* items are identical, so add all children... */
			listIteratorReset(item->subItemsIterator);
			while(listIteratorGetNext(item->subItemsIterator, (Pointer*)&subItem) == ErrorNoError)
			{
				_driverManagerAdd(match->subItems, subItem);
			}
		}
		else
		{
			listAddBack(children, item);
		}
	}
	else
	{
		err = ErrorBadParam;
	}
}

Boolean _driverManagerListComparator(Pointer key, Pointer data)
{
	String one = (String)key;
	String two = (String)((DriverItem)data)->name;

	return (strcmp(one, two) == 0);
}

ErrorCode driverManagerRemove(Driver driver)
{
	ErrorCode err = ErrorNoError;

	// remove driver->rootItem from driverRoot (Ensure not to remove shared
	// DriverItem's

	listRemove(driverCollection, driver);

	return err;
}

ErrorCode driverManagerShowTree(void)
{
	DriverItem item;
	ErrorCode ec = ErrorNoError;

	listIteratorReset(driverRootIterator);
	while(listIteratorGetNext(driverRootIterator, (Pointer*)&item) == ErrorNoError)
	{
		ec = _driverManagerShowTree(item, 0);
	}

	return ec;
}

ErrorCode _driverManagerShowTree(DriverItem item, uint32 level)
{
	uint32 i;

	for(i = 0; i < level; i++) printf(" ");
	printf("%s\n", item->name);

	listIteratorReset(item->subItemsIterator);
	while(listIteratorGetNext(item->subItemsIterator, (Pointer*)&item) == ErrorNoError)
	{
		_driverManagerShowTree(item, level+1);
	}
}

ErrorCode driverContextCreate(DriverContext *dc, String url)
{
	DriverContext context;
	ErrorCode err;

	err = driverContextTraverse(&context, &rootContext, url);

	return err;
}

ErrorCode driverContextExecute(DriverContext dc, String url)
{
	return ErrorNotSupported;
}

ErrorCode driverContextTraverse(DriverContext *to, DriverContext from, String url)
{
	return ErrorNotSupported;
}

ErrorCode driverContextDestroy(DriverContext *dc)
{
	return ErrorNotSupported;
}

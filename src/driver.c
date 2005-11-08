/* ndk - [ driver.c ]
 *
 * Interface for creating and using drivers
 *
 * (c)2005 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <driver.h>
#include <task.h>

typedef enum _DriverEvent
{
	DriverEventBase		= 0,	/* this event is private, it can start anywhere */
	DriverEventExecuteHandler,
	DriverEventHandlerResponse,
	DriverEventQuit
} DriverEvent;

/** hierarchy of DriverItem's from driver.* */
//static List driverRoot = NULL;
//static ListIterator driverRootIterator = NULL;
static DriverItem driverRoot = NULL;
static List driverCollection = NULL;
static ListIterator driverCollectionIterator = NULL;
static struct _DriverContext rootContext;	// needed?

static ErrorCode _driverManagerAdd(List children, DriverItem item);
static ErrorCode _driverManagerEnsure(String loc, DriverItem from, DriverItem *end);
static ErrorCode _driverManagerFindOrAdd(String loc, uint32 len, DriverItem from, DriverItem *end);
static Boolean _driverManagerListComparator(Pointer key, Pointer data);
static ErrorCode _driverManagerShowTree(DriverItem item, uint32 level);
static ErrorCode _driverCommonEntry(void *arg);

ErrorCode driverItemCreateFunction(DriverItem *dItem, String name, DriverParamType returnType, 
											  uint32 numParams, DriverParam params[],
											  DriverItemHandlerFunction func)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode driverItemCreateParameter(DriverItem *dItem, String name, DriverParamType type,
												DriverItemHandlerFunction getHandler,
												DriverItemHandlerFunction setHandler)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode driverItemCreateNamespace(DriverItem *dItem, String name)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode driverItemCreate(DriverItem *dItem, String name, uint32 numParams,
                           DriverParam *params, DriverItemQueryFunction func)
{
	DriverItem di = (DriverItem)malloc(sizeof( struct _DriverItem ) );
	ErrorCode err = ErrorNoError;

	if(di)
	{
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

ErrorCode driverParamCreate(DriverParam *param, String name, DriverParamType type)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode driverParamDestroy(DriverParam *param)
{
	ErrorCode err = ErrorNotImplemented;
	
	return err;
}

ErrorCode driverCreate(Driver *driver)
{
	ErrorCode err = ErrorNoError;
	Driver drv = (Driver)malloc(sizeof( struct _Driver ) );

	if(driver)
	{
		drv->rootItem = NULL;
		drv->baseLoc = NULL;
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
	Task task;

	if(driver)
	{
		drv->rootItem = NULL;
		drv->init = NULL;
		drv->final = NULL;

		if(object)
		{
			if(objectParserGetExportByName(object, "driverInit", &symbol) == ErrorNoError)
			{
				drv->init = (Pointer)((PointerType)object->base + 
											 (PointerType)symbol->section->offset + 
											 (PointerType)symbol->symbolLocation);
			}
			
			if(objectParserGetExportByName(object, "driverFinal", &symbol) == ErrorNoError)
			{
				drv->final = (Pointer)((PointerType)object->base + 
											  (PointerType)symbol->section->offset + 
											  (PointerType)symbol->symbolLocation);
			}
			
			if(drv->init && drv->final)
			{
				/* all's good, create the task for this driver */
				printf("___creating task for driver %x\n", drv);
				taskCreate(&task,
							  NULL,
							  "driverTask",
							  _driverCommonEntry,
							  drv,
							  TaskTypeOS,	/** TODO: move to user space! */
							  4096,
							  128);
			}
			else
			{
				err = ErrorBadParam;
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

ErrorCode driverSetRoot(Driver drv, String loc, DriverItem root)
{
	ErrorCode err = ErrorNoError;
	
	if(drv)
	{
		drv->rootItem = root;
		/** TODO: copy it in?  Copying pointer is not safe! */
		drv->baseLoc = loc;
	}
	else
	{
		err = ErrorBadObject;
	}
	
	return err;
}

ErrorCode driverSetMetaData(Driver driver, String key, String value)
{
	ErrorCode err = ErrorNotImplemented;
	
	// TODO: use hashtable to store meta data about driver
	
	return err;
}

ErrorCode driverGetQueue(Driver drv, MessageQueue *queue)
{
	ErrorCode err = ErrorNoError;
	
	if(drv)
	{
		if(drv->queue)
		{
			*queue = drv->queue;
		}
		else
		{
			/** TODO: better error code */
			err = ErrorBadParam;
		}
	}
	else
	{
		err = ErrorBadObject;
	}
	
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
	driverItemCreateNamespace(&driverRoot, "driver");
	//listCreate(&driverRoot);
	listCreate(&driverCollection);

	//listIteratorCreate(&driverRootIterator, driverRoot);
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
	DriverItem addTo;
	uint32 size;

	if(driver && driver->rootItem)
	{
		if(driver->baseLoc)
		{
			_driverManagerEnsure(driver->baseLoc, driverRoot, &addTo);
		}
		else
		{
			addTo = driverRoot;
		}
		
		/* add this driver to the hierarchy */
		driverItemAdd(addTo, driver->rootItem);
		
		/* and add it to the collection of drivers that make up the hierarchy */
		listAddFront(driverCollection, driver);
	}
	else
	{
		err = ErrorBadObject;
	}

	return err;
}

/* ensure the url described by 'loc' exists, and return the ending DriverItem of it */
static ErrorCode _driverManagerEnsure(String loc, DriverItem from, DriverItem *end)
{
	ErrorCode err = ErrorNoError;
	DriverItem nextFrom;
	uint32 i, len;
	String endLoc;
	
	/* find the location of the next . or end-line */
	endLoc = strchr(loc, '.');
	if(end == NULL)
	{
		/* at the end of the url, so save off the result in end */
		err = _driverManagerFindOrAdd(loc, strlen(loc), from, end);
	}
	else
	{
		_driverManagerFindOrAdd(loc, endLoc - loc, from, &nextFrom);
		err = _driverManagerEnsure(++endLoc, nextFrom, end);
	}
	
	return err;
}

static ErrorCode _driverManagerFindOrAdd(String loc, uint32 len, DriverItem from, DriverItem *end)
{
	ErrorCode err = ErrorNoError;
	
	/* loop through subItems until we find one coresponding to 'loc.'  If not found, 
	 * add a new one
	 */
	
	return err;
}

/** TODO: check if required?  I don't think so, anymore */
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

	ec = _driverManagerShowTree(driverRoot, 0);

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

static ErrorCode _driverCommonEntry(void *arg)
{
	ErrorCode err = ErrorNoError;
	
	DriverItemHandlerFunction function;
	Boolean running = True;
	Driver drv = (Driver)arg;
	DriverVariable returnVar;
	DriverItem drvItem;
	MessageQueue queue;
	Pointer message;
	Pointer list;
	uint32 numArgs;
	uint32 code;
	Task task;
	
	printf("In driverCommonEntry, driver is %x\n", drv);
	
	taskGetCurrent(&task);
	drv->task = task;
	
	printf("DriverInit: %x\n", drv->init);
	if(drv->init(drv) == ErrorNoError)
	{
		printf("___back from init\n");
		/* call the init function */
		taskGetMessageQueue(task, &queue);
		do
		{
			messageQueueReceive(queue, TimeoutInfinite, &message);
			
			messageGetCode(message, &code);
			switch(code)
			{
				case 0/*get*/:
					messageGetArgument(message, 1, (Pointer*)&function);
					messageGetArgument(message, 2, (Pointer*)&drvItem);
					messageGetArgumentList(message, &list, &numArgs);
					
					returnVar = function(drv, &list[2]);
					
					/*
					* construct a response message
					* messageResponse(message, response);
					*/
					break;
				case 1/*quit*/:
					running = False;
					break;
			}
			messageDestroy(message);
			
		} while(running);
	
		printf("DriverFinal: %x\n", drv->final);
		drv->final(drv);
	}
	else
	{
		err = ErrorNotFound; // TODO: real error code!
	}
	
	return err;
}

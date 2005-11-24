/* ndk - [ driver.c ]
 *
 * Interface for creating and using drivers
 *
 * (c)2005 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <driver.h>
#include <task.h>
#include <ctype.h>

typedef enum _DriverEvent
{
	DriverEventBase		= 0,	/* this event is private, it can start anywhere */
	DriverEventExecuteFunction,
	DriverEventQueryParameter,
	DriverEventSetParameter,
	DriverEventHandlerResponse,
	DriverEventQuit
} DriverEvent;

typedef enum _DriverContextTraversalType
{
	DriverContextTraversalTraverse = 1,
	DriverContextTraversalExecute  = 2,
	DriverContextTraversalProperty = 4
} DriverContextTraversalType;

/** hierarchy of DriverItem's from driver.* */
//static List driverRoot = NULL;
//static ListIterator driverRootIterator = NULL;
static DriverItem driverRoot = NULL;
static List driverCollection = NULL;
static ListIterator driverCollectionIterator = NULL;
static DriverContext rootContext;

static ErrorCode _driverManagerAdd(List children, DriverItem item);
static ErrorCode _driverManagerEnsure(String loc, DriverItem from, DriverItem *end);
static ErrorCode _driverManagerFindOrAdd(String loc, uint32 len, DriverItem from, DriverItem *end);
static ErrorCode _driverManagerShowTree(DriverItem item, uint32 level);
static ErrorCode _driverContextTraverse(DriverContext *to, DriverItem from, Pointer contextInfo, String url,
													 DriverContextTraversalType type);
static ErrorCode _driverUrlParseName(String name, String *url);
static ErrorCode _driverUrlParseType(DriverVariable *var, DriverParamType type, String *url);
static ErrorCode _driverUrlParseAssignment(DriverVariable *var, DriverParamType type, String *url);
static ErrorCode _driverCommonEntry(void *arg);
static Boolean _driverManagerListComparator(Pointer key, Pointer data);

ErrorCode driverItemCreateFunction(DriverItem *dItem, String name, DriverParamType returnType, 
											  uint32 numParams, DriverParam params[],
											  DriverItemHandlerFunction func)
{
	ErrorCode err = ErrorNoError;
	DriverItem item;
	 
	if(dItem)
	{
		item = (DriverItem)malloc(sizeof(struct _DriverItem));
	
		if(item)
		{
			/* TODO: copy */
			item->name = name;
			item->numParams = numParams;
			item->params = params;
			item->returnType = returnType;
			
			item->getHandlerFunc = NULL;
			item->setHandlerFunc = NULL;
			item->handlerFunc = func;
			
			listCreate(&item->subItems);
			listIteratorCreate(&item->subItemsIterator, item->subItems);
			
			*dItem = item;
		}
		else
		{
			err = ErrorOutOfMemory;
		}
	}
	else
	{
		err = ErrorBadObject;
	}
	
	//printf("driverItemCreateFunction %x\n", err);	
	return err;
}

ErrorCode driverItemCreateParameter(DriverItem *dItem, String name, DriverParamType type,
												DriverItemHandlerFunction getHandler,
												DriverItemHandlerFunction setHandler)
{
	ErrorCode err = ErrorNoError;
	DriverItem item;
	 
	if(dItem)
	{
		item = (DriverItem)malloc(sizeof(struct _DriverItem));
	
		if(item)
		{
			/* TODO: copy */
			item->name = name;
			item->numParams = 0;
			item->params = NULL;
			item->returnType = type;
			
			item->handlerFunc = NULL;
			item->getHandlerFunc = getHandler;
			item->setHandlerFunc = setHandler;
			
			listCreate(&item->subItems);
			listIteratorCreate(&item->subItemsIterator, item->subItems);
			
			*dItem = item;
		}
		else
		{
			err = ErrorOutOfMemory;
		}
	}
	else
	{
		err = ErrorBadObject;
	}
	
	//printf("driverItemCreateParameter %x\n", err);
	return err;
}

ErrorCode driverItemCreateNamespace(DriverItem *dItem, String name)
{
	ErrorCode err = ErrorNoError;
	DriverItem item;
	 
	if(dItem)
	{
		item = (DriverItem)malloc(sizeof(struct _DriverItem));
	
		if(item)
		{
			/* TODO: copy */
			item->name = name;
			item->numParams = 0;
			item->params = NULL;
			item->returnType = DriverParamVoid;
			
			item->handlerFunc = NULL;
			item->getHandlerFunc = NULL;
			item->setHandlerFunc = NULL;
			
			listCreate(&item->subItems);
			listIteratorCreate(&item->subItemsIterator, item->subItems);
			
			*dItem = item;
		}
		else
		{
			err = ErrorOutOfMemory;
		}
	}
	else
	{
		err = ErrorBadObject;
	}
	
	//printf("driverItemCreateNamespace %x\n", err);
	return err;
}

ErrorCode driverItemAdd(DriverItem root, DriverItem child)
{
	ErrorCode err = ErrorNoError;

	//printf("driverItemAdd %x %x\n", root, child);
	if(root)
	{
		if(child)
		{
			//printf("___adding %s\n", child->name);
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

	//printf("driverItemAdd %x\n", err);
	return err;
}

ErrorCode driverParamCreate(DriverParam *dParam, String name, DriverParamType type)
{
	ErrorCode err = ErrorNoError;
	DriverParam param;
	
	//printf("creating param %s\n", name);
	
	if(dParam)
	{
		param = (DriverParam)malloc(sizeof( struct _DriverParam ));
		
		if(param)
		{
			/** TODO: copy, not set */
			param->name = name;
			param->type = type;
			
			*dParam = param;
		}
		else
		{
			err = ErrorOutOfMemory;
		}
	}
	else
	{
		err = ErrorBadObject;
	}
	
	//printf("driverParamCreate %x\n", err);
	return err;
}

ErrorCode driverParamDestroy(DriverParam *param)
{
	ErrorCode err = ErrorNoError;
	
	if(param)
	{
		free(*param);
		*param = NULL;
	}
	else
	{
		err = ErrorBadObject;
	}
	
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
		drv->init = NULL;
		drv->final = NULL;
		drv->initSemaphore = NULL;
		drv->initReturnCode = ErrorNotImplemented;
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
	Driver drv;
	Task task;

	if(driver)
	{
		driverCreate(driver);
		drv = *driver;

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
			
			/* check if we have the proper functions defined in this object (therefore making a valid 
			 * driver object)
			 */
			if(drv->init && drv->final)
			{
				/* create a semaphore to sync the driver task with this one.  We want the driver's init() function 
				 * to be run within the driver's task, but we also don't want this function to wait until that's 
				 * finished so that it can return a proper error code 
				 */
				
				semaphoreCreate(&drv->initSemaphore, SemaphoreTypeFIFO, 0);
				
				printf("___creating task for driver %x\n", drv);
				taskCreate(&task,
							  NULL,
							  "driverTask",
							  _driverCommonEntry,
							  drv,
							  TaskTypeOS,	/** TODO: move to user space! */
							  4096*2,
							  128);
				printf("___got task %x, waiting on init\n", task);
				
				semaphoreDown(drv->initSemaphore, TimeoutInfinite);
				
				/* single use semaphore... no longer needed, so get rid of it */
				semaphoreDestroy(&drv->initSemaphore);
				
				printf("___init done, errCode == %x\n", drv->initReturnCode);
				err = drv->initReturnCode;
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
	
	printf("___DriverSetRoot %x %x %s\n", drv, root, loc);
	if(drv)
	{
		drv->rootItem = root;
		
		if(loc != NULL)
		{
			if(strcmp(loc, "driver") == 0)
			{
				/* a starting namespace of driver is implied, remove it if specified */
				loc = NULL;
			}
			else if(strncmp(loc, "driver.", strlen("driver.")) == 0)
			{
				/* else if the namespace begins with driver., remove it */
				loc += strlen("driver.");
			}
		}
		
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
			/* queue is set in _driverCommonEntry */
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


ErrorCode driverReserveIrq(Driver drv, uint32 irq)
{
	ErrorCode err = ErrorNoError;
	
	//printf("reserving irq %d\n", irq);
	
	return err;
}

ErrorCode driverReservePort(Driver drv, uint32 port)
{
	ErrorCode err = ErrorNoError;
	
	//printf("reserving port %d\n", port);
	
	return err;
}

ErrorCode driverReserveMemory(Driver drv, uint32 page)
{
	ErrorCode err = ErrorNoError;
	
	//printf("reserving memory page %d\n", page);
	
	return err;
}

ErrorCode driverReserveIrqRange(Driver drv, uint32 lowest, uint32 highest)
{
	ErrorCode err = ErrorNoError;
	
	//printf("reserving irq range %d to %d\n", lowest, highest);
	
	return err;
}

ErrorCode driverReservePortRange(Driver drv, uint32 lowest, uint32 highest)
{
	ErrorCode err = ErrorNoError;
	
	//printf("reserving port range %d to %d\n", lowest, highest);

	return err;
}

ErrorCode driverReserveMemoryRange(Driver drv, uint32 lowest, uint32 highest)
{
	ErrorCode err = ErrorNoError;
	
	//printf("reserving memory range %d to %d\n", lowest, highest);
	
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
	/* create root driverItem */
	driverItemCreateNamespace(&driverRoot, "driver");
	
	/* create the driver object list */
	listCreate(&driverCollection);
	listIteratorCreate(&driverCollectionIterator, driverCollection);
	
	/* create root driverContext */
	rootContext = (DriverContext)malloc(sizeof(struct _DriverContext));
	rootContext->location = driverRoot;
	rootContext->contextInfo = NULL;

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
	
	printf("driverManagerAdd %x %x\n", driver, driver ? driver->rootItem : -1);

	if(driver && driver->rootItem)
	{
		if(driver->baseLoc)
		{
			printf("***Ensuring %s, root is \n", driver->baseLoc, driverRoot);
			_driverManagerEnsure(driver->baseLoc, driverRoot, &addTo);
		}
		else
		{
			printf("***Adding directly to root\n");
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
	printf("___ensure %s ->", loc);
	endLoc = strchr(loc, '.');
	printf(" %d\n", endLoc);
	if(endLoc == NULL)
	{
		/* at the end of the url, so save off the result in end */
		err = _driverManagerFindOrAdd(loc, strlen(loc), from, end);
	}
	else
	{
		*endLoc = '\0';	// why can't I do this?
		_driverManagerFindOrAdd(loc, endLoc - loc, from, &nextFrom);
		err = _driverManagerEnsure(++endLoc, nextFrom, end);
	}
	
	return err;
}

static ErrorCode _driverManagerFindOrAdd(String name, uint32 len, DriverItem from, DriverItem *end)
{
	ErrorCode err = ErrorNoError;
	DriverItem match, namespace;
	
	/* loop through subItems until we find one coresponding to 'loc.'  If not found, 
	 * add a new one
	 */
	
	// does this item already exist?
	if(listFind(from->subItems, _driverManagerListComparator, name, (Pointer*)&match) == ErrorNoError)
	{
		*end = match;
	}
	else
	{
		// create a new item (of type namespace) and add it into the train of items
		driverItemCreateNamespace(&namespace, name);
		driverItemAdd(from, namespace);
		
		*end = namespace;
	}
	
	
	return err;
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

ErrorCode _driverManagerShowTree(DriverItem rootItem, uint32 level)
{
	uint32 i;
	DriverItem item;

	for(i = 0; i < level; i++) printf(" ");
	printf("%s\n", rootItem->name);

	listIteratorReset(rootItem->subItemsIterator);
	while(listIteratorGetNext(rootItem->subItemsIterator, (Pointer*)&item) == ErrorNoError)
	{
		_driverManagerShowTree(item, level+1);
	}
}

ErrorCode driverContextCreate(DriverContext *dc, String url)
{
	DriverContext context;
	ErrorCode err;

	err = driverContextTraverse(&context, rootContext, url);
	
	*dc = context;

	return err;
}

ErrorCode driverContextExecute(DriverContext dc, String url)
{
	ErrorCode err = ErrorNoError;
	
	printf("dc execute %x %s\n", dc, url);
	if(dc)
	{
		if(url)
		{
			printf("Executing to %s\n", url);
			/* to is NULL... we don't save off the resultant context in an execute */
			_driverContextTraverse(NULL, dc->location, dc->contextInfo, url,
										  DriverContextTraversalTraverse | DriverContextTraversalExecute);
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

ErrorCode driverContextTraverse(DriverContext *to, DriverContext from, String url)
{
	ErrorCode err = ErrorNoError;
	
	if(from && to)
	{
		if(url)
		{
			printf("Travsering to %s\n", url);
			_driverContextTraverse(to, from->location, from->contextInfo, url,
										  DriverContextTraversalTraverse | DriverContextTraversalExecute);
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

static ErrorCode _driverContextTraverse(DriverContext *to, DriverItem from, Pointer contextInfo, String url,
												   DriverContextTraversalType type)
{
	ErrorCode err = ErrorNoError;
	DriverContext newCtx;
	DriverItem newItem;
	char itemName[DRIVER_ITEM_MAX_LENGTH+1];
	String endLoc;
	
	/* extract the next chunk and save off in itemName */
	/* TODO: replace this code... should extract only DriverItem name, not paramters, brackets, etc */
	/* _driverContextParseName(url, itemName, &endLoc);
	 * parse url, place the name of item in itemName, and return a pointer to the end of the name (therefore the 
	 * beginning of the function properties, or the assignment operation) in endLoc
	 */
	/*
	endLoc = strchr(url, '.');
	if(endLoc == NULL)
	{
		strcpy(itemName, url);
	}
	else
	{
		printf("rest of url %s %d\n", endLoc, endLoc - url);
		strncpy(itemName, url, endLoc - url);
		itemName[endLoc - url] = '\0';
	}
	*/
	endLoc = url;
	_driverUrlParseName(itemName, &endLoc);

	printf("___traverse %s\n", itemName);
	if(listFind(from->subItems, _driverManagerListComparator, itemName, &newItem) == 0)
	{
		/* okay, we've found the correct item, perform any necesary actions to travserse to it */
		if(newItem->handlerFunc)
		{
			/* this is a function call */
			if(type & DriverContextTraversalExecute)
			{
			}
			else
			{
			}
		}
		else if(newItem->getHandlerFunc && newItem->setHandlerFunc)
		{
			/* this is a property */
			if(type & DriverContextTraversalProperty)
			{
			}
			else
			{
			}
		}
		else
		{
			/* this is a namespace, never anything to do here */
		}
		
		//if(endLoc == NULL)
		if(endLoc[0] != '.')
		{
			if(to)
			{
				newCtx = (DriverContext)malloc(sizeof(struct _DriverContext));
				newCtx->location = newItem;
				newCtx->contextInfo = contextInfo;
				
				*to = newCtx;
			}
		}
		else
		{
			/** TODO: update contextInfo by calling functions, if available */
			err = _driverContextTraverse(to, newItem, contextInfo, endLoc+1, type);
		}
	}
	else
	{
		err = ErrorNotFound;
	}
	
	return err;
}

/**
 * @param name is a caller allocate string of atleast DRIVER_ITEM_MAX_LENGTH characters
 * @param url is the string to parse.  The ending position is then returned in url.
 */
static ErrorCode _driverUrlParseName(String name, String *url)
{
	ErrorCode err = ErrorNoError;
	String str = *url;
	uint32 pos = 0, namePos = 0;

	/* skip over white space */
	while(str[pos] == ' ') pos++;
	
	/* copy identifier into name (must start with letter!) */
	if(isalpha(str[pos]))
	{
		name[namePos++] = str[pos++];
		
		/* but the rest can be alpha-numeric */
		while(isalnum(str[pos]))
		{
			name[namePos++] = str[pos++];
			
			/* ensure we haven't been supplied an invalid identifier (too long!) */
			if(namePos > DRIVER_ITEM_MAX_LENGTH)
			{
				err = ErrorBadParam;
				break;
			}
		}
		
		/* remember to null terminate, and update url */
		if(!err) 
		{
			name[namePos] = '\0';
			*url = &str[pos];
		}
	}
	else
	{
		err = ErrorBadParam;
	}
	return err;
}

static ErrorCode _driverUrlParseType(DriverVariable *var, DriverParamType type, String *url)
{
	ErrorCode err = ErrorNoError;
	Boolean isSigned;
	String str = *url;
	uint32 pos = 0, namePos = 0, bitLength;

	/* skip over white space */
	while(str[pos] == ' ') pos++;
		
	switch(type)
	{
		case DriverParamVoid:
			memset(var, 0, sizeof(DriverVariable));
			break;
			
		case DriverParamCharacter:
			var->character = str[pos];
			break;
			
		case DriverParamString:
			break;
		case DriverParamStringUtf:
			break;
			
		case DriverParamInteger64:
			isSigned = True;
			bitLength = 64;
		case DriverParamInteger32:
			isSigned = True;
			bitLength = 32;
		case DriverParamInteger16:
			isSigned = True;
			bitLength = 16;
		case DriverParamInteger8:
			isSigned = True;
			bitLength = 8;
			break;
			
		case DriverParamUnsignedInteger64:
			isSigned = False;
			bitLength = 64;
		case DriverParamUnsignedInteger32:
			isSigned = False;
			bitLength = 32;
		case DriverParamUnsignedInteger16:
			isSigned = False;
			bitLength = 16;
		case DriverParamUnsignedInteger8:
			isSigned = False;
			bitLength = 8;
			break;
		
		case DriverParamBoolean:
			break;
			
		case DriverParamPointer:
			break;
	}
	
	return err;
}

static ErrorCode _driverUrlParseAssignment(DriverVariable *var, DriverParamType type, String *url)
{
	ErrorCode err = ErrorNoError;
	String str = *url;
	uint32 pos = 0, namePos = 0;

	/* skip over white space */
	while(str[pos] == ' ') pos++;
	
	if(str[pos] == '=')
	{
		*url = &str[pos];
		err = _driverUrlParseType(var, type, url);
	}
	else
	{
		err = ErrorBadParam;
	}
	
	return err;
}

ErrorCode driverContextDestroy(DriverContext *dc)
{
	ErrorCode err = ErrorNoError;
	
	if(dc)
	{
		free(*dc);
		
		*dc = NULL;
	}
	else
	{
		err = ErrorBadObject;
	}
	
	return err;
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
	
	//printf("DriverInit: %x\n", drv->init);
	drv->initReturnCode = drv->init(drv);
	semaphoreUp(drv->initSemaphore);
	
	if(drv->initReturnCode == ErrorNoError)
	{
		/* call the init function */
		taskGetMessageQueue(task, &queue);
		do
		{
			printf("Waiting for driver event\n");
			messageQueueReceive(queue, TimeoutInfinite, &message);
			
			messageGetCode(message, &code);
			switch(code)
			{
				case 0:
					messageGetArgument(message, 1, (Pointer*)&function);
					messageGetArgument(message, 2, (Pointer*)&drvItem);
					messageGetArgumentList(message, &list, &numArgs);
					
					returnVar = function(drv, &list[2]);
					
					/*
					 * construct a response message
					 * messageResponse(message, response);
					 */
					break;
				case 1:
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

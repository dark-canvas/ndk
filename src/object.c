#include "object.h"

static List objectParsers;
static ListIterator objectParserIterator;

ErrorCode objectParsersInit(void)
{
	listCreate(&objectParsers);
	listIteratorCreate(&objectParserIterator, objectParsers);
}

ErrorCode objectParsersFinal(void)
{
	listDestroy(&objectParsers);
}

ErrorCode objectParserAdd(const char *formatName, ObjectParserCreateFunction create,
                                                  ObjectParserDestroyFunction destroy)
{
	ObjectParser parser = (ObjectParser)malloc(sizeof(struct _ObjectParser));

	parser->name = formatName;
	parser->create = create;
	parser->destroy = destroy;

	listAddFront(objectParsers, parser);
}

ErrorCode objectParserSetPrivateData(Object obj, void *privateData)
{
	obj->privateData = privateData;

	return ErrorNoError;
}

ErrorCode objectParserGetPrivateData(Object obj, void **privateData)
{
	*privateData = obj->privateData;

	return ErrorNoError;
}

ErrorCode objectParserCreateSection(ObjectSection *objSection, uint8 *name, uint32 id, uint32 offset, uint32 length, uint32 alignment)
{
	ObjectSection section = (ObjectSection)malloc(sizeof(struct _ObjectSection));

	section->name = name;
	section->id = id;
	section->offset = offset;
	section->length = length;
	section->alignment = alignment;

	listCreate(&section->symbols);
	listIteratorCreate(&section->symbolIterator, section->symbols);

	*objSection = section;

	return ErrorNoError;
}

ErrorCode objectParserAddSection(Object obj, ObjectSection section)
{
	listAddFront(obj->sections, section);

	return ErrorNoError;
}

ErrorCode objectParserGetSection(Object obj, uint8 *name, ObjectSection *section)
{
	ErrorCode err = ErrorNotFound;
	ObjectSection asection;

	listIteratorReset(obj->sectionIterator);

	while(listIteratorGetNext(obj->sectionIterator, (void**)&asection) == ErrorNoError)
	{
		if(strcmp(asection->name, name) == 0)
		{
			*section = asection;
			err = ErrorNoError;
			break;
		}
	}

	return err;
}

ErrorCode objectParserGetSectionById(Object obj, uint32 id, ObjectSection *section)
{
	ErrorCode err = ErrorNotFound;
	ObjectSection asection;

	listIteratorReset(obj->sectionIterator);

	while(listIteratorGetNext(obj->sectionIterator, (void**)&asection) == ErrorNoError)
	{
		if(asection->id == id)
		{
			*section = asection;
			err = ErrorNoError;
			break;
		}
	}

	return err;
}

ErrorCode objectCreate(Object *obj, void *buffer, uint32 length)
{
	ObjectParser objectParser;
	Object object;
	ErrorCode ec;

	object = (Object)malloc(sizeof(struct _Object));

	listIteratorReset(objectParserIterator);

	/**
	 * Loop through all the object parsers and find one that'll be able to
	 * parse this format of object
	 */
	while((ec = listIteratorGetNext(objectParserIterator, (void**)&objectParser)) == ErrorNoError)
	{
		if((ec = objectParser->create(object, buffer, length)) == ErrorNoError)
		{
			printf("Object is of type %d\n", objectParser->name);
			break;
		}
	}

	listIteratorCreate(&object->sectionIterator, object->sections);
	*obj = object;

	return ec;
}

ErrorCode objectDestroy(Object *obj)
{
	ErrorCode ec = ErrorNoError;

	if(obj)
	{
		(*obj)->parser->destroy(*obj);
		free(*obj);
		*obj = NULL;
	}
	else
	{
		ec = ErrorBadParam;
	}

	return ec;
}

ErrorCode objectGetImportList(Object obj, List *imports)
{
	ErrorCode ec = ErrorNoError;

	if(obj)
	{
		//obj->parser->getImportList(obj, imports);
	}
	else
	{
		ec = ErrorBadParam;
	}

	return ec;
}

ErrorCode objectGetExportList(Object obj, List *exports)
{
	ErrorCode ec = ErrorNoError;

	if(obj)
	{
		//obj->parser->getExportList(obj, exports);
	}
	else
	{
		ec = ErrorBadParam;
	}

	return ec;
}

ErrorCode objectGetSectionList(Object obj, List *sections)
{
	ErrorCode ec = ErrorNoError;

	if(obj)
	{
		//obj->parser->getSectionList(obj, sections);
	}
	else
	{
		ec = ErrorBadParam;
	}

	return ec;
}

ErrorCode objectLink(Object obj1, Object obj2)
{
}

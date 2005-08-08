#include "object.h"

static List objectParsers;
static ListIterator objectParserIterator;

static ErrorCode _objectLink(Object obj1, Object obj2);

ErrorCode objectParsersInit(void)
{
	listCreate(&objectParsers);
	listIteratorCreate(&objectParserIterator, objectParsers);
}

ErrorCode objectParsersFinal(void)
{
	listDestroy(&objectParsers);
}

ErrorCode objectParserAdd(char *formatName, ObjectParserCreateFunction create,
                                            ObjectParserDestroyFunction destroy)
{
	ObjectParser parser = (ObjectParser)malloc(sizeof(struct _ObjectParser));

	parser->name = formatName;
	parser->create = create;
	parser->destroy = destroy;

	listAddBack(objectParsers, parser);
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
	listAddBack(obj->sections, section);

	return ErrorNoError;
}

ErrorCode objectParserGetSection(Object obj, uint8 *name, ObjectSection *section)
{
	ErrorCode err = ErrorNotFound;
	ObjectSection asection;

	listIteratorReset(obj->sectionsIterator);

	while(listIteratorGetNext(obj->sectionsIterator, (void**)&asection) == ErrorNoError)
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

	listIteratorReset(obj->sectionsIterator);

	while(listIteratorGetNext(obj->sectionsIterator, (void**)&asection) == ErrorNoError)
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

ErrorCode objectCreate(Object *obj, char *name, void *buffer, uint32 length)
{
	ObjectParser objectParser;
	Object object;
	ErrorCode ec;

	objectCreateEmpty(&object);

	listIteratorReset(objectParserIterator);

	/**
	 * Loop through all the object parsers and find one that'll be able to
	 * parse this format of object
	 */
	while((ec = listIteratorGetNext(objectParserIterator, (void**)&objectParser)) == ErrorNoError)
	{
		if((ec = objectParser->create(object, buffer, length)) == ErrorNoError)
		{
			printf("Object is of type %s\n", objectParser->name);
			break;
		}
	}

	object->name = name;

	*obj = object;

	return ec;
}

ErrorCode objectCreateEmpty(Object *obj)
{
	Object object;
	ErrorCode ec = ErrorNoError;

	object = (Object)malloc(sizeof(struct _Object));

	listCreate(&object->sections);
	listIteratorCreate(&object->sectionsIterator, object->sections);

	listCreate(&object->imports);
	listIteratorCreate(&object->importsIterator, object->imports);

	listCreate(&object->exports);
	listIteratorCreate(&object->exportsIterator, object->exports);

	listCreate(&object->relocations);
	listIteratorCreate(&object->relocationsIterator, object->relocations);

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

ErrorCode objectGetSectionIterator(Object obj, ListIterator *iterator)
{
	ErrorCode ec = ErrorNoError;

	if(obj)
	{
		*iterator = obj->sectionsIterator;
	}
	else
	{
		*iterator = NULL;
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

ErrorCode objectSetBase(Object obj, void *base)
{
	ErrorCode ec = ErrorNoError;

	if(obj)
	{
		obj->base = (uint8*)base;
	}
	else
	{
		ec = ErrorBadParam;
	}

	return ec;
}

ErrorCode objectLink(Object obj1, Object obj2)
{
	printf("Object Link - %s <-> %s\n", obj1->name, obj2->name);

	//_objectLink(obj1, obj2);
	_objectLink(obj2, obj1);
}

ErrorCode _objectLink(Object obj1, Object obj2)
{
	ObjectRelocation reloc;
	ObjectSymbol import, export;

	/* loop through all the relocations of obj1, and see if obj2 can satisfy them */
	listIteratorReset(obj1->relocationsIterator);
	while(listIteratorGetNext(obj1->relocationsIterator, (void**)&reloc) == ErrorNoError)
	{
		import = reloc->symbol;
		objectParserGetExportById(obj2, reloc->symbolId, &export);

		if(import && export)
		{
			printf("Performing relocation for %s\n", import->symbolName);
		}
		else
		{
			if(import)
				printf("Cannot link %s %x\n", import ? import->symbolName : "NULL", export);
		}

		//printf("   %d %d %d %d %d\n", reloc->symbolId, reloc->sectionId, reloc->location,
		//	reloc->length, reloc->relative);
	}
}

ErrorCode objectDump(Object obj)
{
	ObjectSymbol symbol;
	ObjectSection section;
	ObjectRelocation reloc;

	printf("Object [%s] @ %x\n", obj->name, obj->base);

	printf("Sections:\n");
	listIteratorReset(obj->sectionsIterator);
	while(listIteratorGetNext(obj->sectionsIterator, (void**)&section) == ErrorNoError)
	{
		printf("   %s (%d) @ %d for %d bytes with %d alignment\n",
			section->name, section->id, section->offset, section->length, section->alignment);
	}

	printf("Imports:\n");
	listIteratorReset(obj->importsIterator);
	while(listIteratorGetNext(obj->importsIterator, (void**)&symbol) == ErrorNoError)
	{
		printf("   %s (%d) @ %d %x\n",
			symbol->symbolName, symbol->symbolId, symbol->symbolLocation, symbol);
	}

	/*
	printf("Exports:\n");
	listIteratorReset(obj->exportsIterator);
	while(listIteratorGetNext(obj->exportsIterator, (void**)&symbol) == ErrorNoError)
	{
		printf("   %s (%d) @ %d\n",
			symbol->symbolName, symbol->symbolId, symbol->symbolLocation);
	}
	*/

	printf("Relocations:\n");
	listIteratorReset(obj->relocationsIterator);
	while(listIteratorGetNext(obj->relocationsIterator, (void**)&reloc) == ErrorNoError)
	{
		if(reloc->symbolId)
		{
			printf("   %d %d %d %d %d %x\n", reloc->symbolId, reloc->sectionId, reloc->location,
				reloc->length, reloc->relative, reloc->symbol);
		}
	}
}

ErrorCode objectParserCreateSymbol(ObjectSymbol *symbol, uint8 *name, uint32 id, uint32 location)
{
	ObjectSymbol sym = (ObjectSymbol)malloc(sizeof(struct _ObjectSymbol));

	sym->symbolName = name;
	sym->symbolId = id;
	sym->symbolLocation = location;

	*symbol = sym;
	return ErrorNoError;
}

ErrorCode objectParserAddImport(Object obj, ObjectSymbol import)
{
	listAddBack(obj->imports, import);
}

ErrorCode objectParserAddExport(Object obj, ObjectSymbol export, ObjectSection section)
{
	listAddBack(obj->exports, export);
}

ErrorCode objectParserGetImportById(Object obj, uint32 id, ObjectSymbol *symbol)
{
	ErrorCode ec = ErrorNotFound;
	ObjectSymbol sym;

	*symbol = NULL;

	listIteratorReset(obj->importsIterator);
	while(listIteratorGetNext(obj->importsIterator, (void**)&sym) == ErrorNoError)
	{
		if(sym->symbolId == id)
		{
			*symbol = sym;
			ec = ErrorNoError;
			break;
		}
	}

	return ec;
}

ErrorCode objectParserGetExportById(Object obj, uint32 id, ObjectSymbol *symbol)
{
	ErrorCode ec = ErrorNotFound;
	ObjectSymbol sym;

	*symbol = NULL;

	listIteratorReset(obj->exportsIterator);
	while(listIteratorGetNext(obj->exportsIterator, (void**)&sym) == ErrorNoError)
	{
		if(sym->symbolId == id)
		{
			*symbol = sym;
			ec = ErrorNoError;
			break;
		}
	}

	return ec;
}

ErrorCode objectParserCreateRelocation(ObjectRelocation *rec, ObjectSection section, ObjectSymbol symbol,
                                       uint32 location, uint8 length, Boolean relative)
{
	ObjectRelocation reloc = (ObjectRelocation)malloc(sizeof(struct _ObjectRelocation));

	if(symbol)
	{
		reloc->symbolId = symbol->symbolId;
	}
	else
	{
		reloc->symbolId = 0;
	}
	reloc->symbol = symbol;
	reloc->sectionId = section->id;
	reloc->location = location;
	reloc->length = length;
	reloc->relative = relative;

	*rec = reloc;

	return ErrorNoError;
}

ErrorCode objectParserAddRelocation(Object obj, ObjectRelocation rec)
{
	listAddBack(obj->relocations, rec);

	return ErrorNoError;
}

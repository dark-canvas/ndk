/* ndk - [ queue.h ]
 *
 * Basic abstract queue class
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

/**
 * @defgroup Queue queue.h: Abstract queue class
 * @ingroup core
 *
 * This file defines a interface for working with simple queues
 */
/** @{ */

/** \TODO: cleanup this header!  Divide it into Object and ObjectParser,
    possibly also adding an ObjectSection and ObjectSymbol API */

#ifndef __ndk_object_h__
#define __ndk_object_h__

#include <list.h>
#include <errorCodes.h>
#include <types.h>

typedef struct _Object *Object;
typedef struct _ObjectParser *ObjectParser;

struct _Object
{
	const uint8 *name;
	uint8 *base;
	uint32 length;
	ObjectParser parser;
	List         sections;
	ListIterator sectionIterator;
	void *privateData;
};

typedef struct _ObjectSymbol
{
	uint8 *symbolName;
	uint32 symbolLocation;
	uint32 sectionNumber;
} *ObjectSymbol;

typedef struct _ObjectSection
{
	uint8 *name;
	uint32 id;
	uint32 offset;
	uint32 length;
	uint8  alignment;  // byteAlignment = pow(2, alignment)
	List   symbols;
	ListIterator symbolIterator;
} *ObjectSection;

// move these into an objectParser file?
typedef ErrorCode (*ObjectParserCreateFunction)(Object obj, void *buffer, uint32 length);
typedef ErrorCode (*ObjectParserDestroyFunction)(Object obj);

struct _ObjectParser
{
	const uint8 *name;
	ObjectParserCreateFunction create;
	ObjectParserDestroyFunction destroy;
};

/**
 * objectCreate() will take the C object code pointed to by 'buffer' and
 * gather all the appropriate information from it (symbols, sections, etc)
 */
ErrorCode objectCreate(Object *obj, void *buffer, uint32 length);
ErrorCode objectDestroy(Object *obj);
ErrorCode objectGetImportList(Object obj, List *imports);
ErrorCode objectGetExportList(Object obj, List *exports);
ErrorCode objectGetSectionList(Object obj, List *sections);
ErrorCode objectLink(Object obj1, Object obj2);

ErrorCode objectParserInit(void);
ErrorCode objectParserFinal(void);
ErrorCode objectParserAdd(const char *formatName, ObjectParserCreateFunction create,
                                                  ObjectParserDestroyFunction destroy);
ErrorCode objectParserRemove(ObjectParser parser);

ErrorCode objectParserCreateSection(ObjectSection *section, uint8 *name, uint32 id, uint32 offset, uint32 length, uint32 alignment);
ErrorCode objectParserAddSection(Object obj, ObjectSection section);
ErrorCode objectParserGetSection(Object obj, uint8 *name, ObjectSection *section);
ErrorCode objectParserGetSectionById(Object obj, uint32 id, ObjectSection *section);

ErrorCode objectParserCreateSymbol(ObjectSymbol *symbol, uint8 *name, uint32 id, uint32 location);
//ErrorCode objectParsetSymbolSetSection(ObjectSymbol symbol, ObjectSection section);
//ErrorCode objectParserAddSymbol(ObjectSection section, ObjectSymbol symbol);
// above, or below...
ErrorCode objectParserAddImport(Object obj, ObjectSymbol import);
ErrorCode objectParserAddExport(Object obj, ObjectSymbol export, ObjectSection section);

ErrorCode objectParserSetPrivateData(Object obj, void *privateData);
ErrorCode objectParserGetPrivateData(Object obj, void **privateData);

#endif

/* @} */

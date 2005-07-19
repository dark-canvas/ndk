/* ndk - [ objectKernel.h ]
 *
 * Implements an 'Object' class for the kernel
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "objectKernel.h"
#include "object.h"

#define addSymbol(sym)	\
	{ "#sym#", (void*)sym }

Object objectKernel;

typedef struct _SymbolMapping
{
	char *name;
	void *location;
} SymbolMapping;

extern void *textEnd;
extern void *dataEnd;
extern void *bssEnd;

static const SymbolMapping symMappings[] =
{
	addSymbol("consoleClear"),
	addSymbol("consoleLockScrollWindow"),
	addSymbol("printf"),
	addSymbol("inportb"),
	addSymbol("memcpy"),
	// TODO: remove memory*
	addSymbol("memoryAllocPage"),
	addSymbol("memoryFreePage"),
	// malloc?
	addSymbol("memset"),
	addSymbol("messageQueueCreate"),
	addSymbol("messageQueueDestroy"),
	addSymbol("messageQueuePeek"),
	addSymbol("messageQueueReceive"),
	addSymbol("messageQueueSend"),
	addSymbol("mutexCreate"),
	addSymbol("mutexDestroy"),
	addSymbol("mutexLock"),
	addSymbol("mutexUnlock"),
	addSymbol("outportb"),
	addSymbol("outportw"),
	addSymbol("printf"),
	//{ "multibootInfo"  , (long)multibootInfo  , 0 },
	addSymbol("strcmp"),
	addSymbol("strncmp"),
	addSymbol("timerGetTicks"),
	{ (char *)NULL , NULL }
};

ErrorCode objectKernelInit(void)
{
	uint32 i = 0;
	ObjectSection text, data, bss;
	ObjectSymbol symbol;

	objectCreateEmpty(&objectKernel);

	// add .text and .data sections from textStart...End, etc, linker script defines
	// (remember, multiboot is not portable across arch's)
	printf("___%x %x %x\n", &textEnd, &dataEnd, &bssEnd);
	objectParserCreateSection(&text, ".text", 1, 0x00100000, (long)&textEnd - 0x00100000, 2);
	objectParserCreateSection(&text, ".data", 2, (long)&textEnd, (long)&dataEnd - (long)&textEnd, 2);
	objectParserCreateSection(&text, ".bss", 3, (long)&dataEnd, (long)&bssEnd - (long)&dataEnd, 2);

	while(symMappings[i].name)
	{
		// add symbol in .text section
		objectParserCreateSymbol(&symbol, symMappings[i].name, i, symMappings[i].location - 0x00100000);

		objectParserAddExport(objectKernel, symbol, text);

		i++;
	}

	return ErrorNoError;
}

ErrorCode objectKernelFinal(void)
{
	return ErrorNoError;
}

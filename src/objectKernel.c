/* ndk - [ objectKernel.h ]
 *
 * Implements an 'Object' class for the kernel
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "objectKernel.h"

#define addSymbol(sym)	\
	{ "#sym#", (void*)sym }

Object objectKernel;

typedef struct _SymbolMapping
{
	char *name;
	void *location;
} SymbolMapping;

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

	// add .text and .data sections from textStart...End, etc, linker script defines
	// (remember, multiboot is not portable across arch's)

	while(symMappings[i].name)
	{
		// add symbol in .text section
	}

	return ErrorNoError;
}

ErrorCode objectKernelFinal(void)
{
	return ErrorNoError;
}

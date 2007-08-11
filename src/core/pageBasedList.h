/* ndk - [ pageBasedList.h ]
 *
 * (c)2007 dcipher / neuraldk
 *           www.neuraldk.org
 */

/**
* @defgroup Utilities pageBasedList.h: Page based linked list
* @ingroup core
*
* This file defines an iterface for a linked list allocated in pages 
*/
/** @{ */

#ifndef __ndk_page_based_list__
#define __ndk_page_based_list__

#include <errorCodes.h>
#include <types.h>
#include <arch/i386/pager.h>

typedef PhysicalAddress PageListId;
typedef struct _PageList *PageList;

/** 
 * due to the main consumers of PageList being already synchronized (mutex, semaphore, and 
 * messageQueue), and for reasons of simplicity, these routines will be developed without 
 * mutexes or any form of thread safety.
 */

ErrorCode pageListCreate(PageListId *listId, uint32 offsetInFirstPage);
ErrorCode pageListMap(PageListId id, PageList *handle);
ErrorCode pageListUnmap(PageListId id);
ErrorCode pageListDestroy(PageList *handle);
ErrorCode pageListDestroyById(PageListId listId);
/** could remap handle, hense pointer to pointer */
ErrorCode pageListAdd(PageList *handle, Pointer data );  /* data should be a physical mem descriptor! */
/** could remap handle, hense pointer to pointer */
ErrorCode pageListRemove(PageList *handle, Pointer data);

#endif

/** @} */

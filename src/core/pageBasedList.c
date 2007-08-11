#include "pageBasedList.h"

#include <assert.h>

/**
 * Singly linked for page based linked list.  Doubly would limit the 
 * number of items per page (thus increasing the number of reallocs required)
 * and increases complexity.  Users require only forward traversal (main 
 * users are mutex and semaphore) 
 */
typedef struct _PageListNode
{
   uint32 next;
   Pointer data;  /* points to a physical memory descriptor? */
} PageListNode;

/* 4096/sizeof(PageListNode) - sizeof_variables_above/sizeof(PageListNode) */
#define NODES_PER_FIRST_PAGE  (512 - 3)
/* 4096/sizeof(PageListNode) - sizeof_variables_above/sizeof(PageListNode) */
#define NODES_PER_PAGE        (4096 / sizeof(PageListNode) - 1)

#define PAGE_LIST_NO_NEXT     (0xffffffff)

struct _PageList
{
   PhysicalAddress nextPage;
   uint32 totalPages;
   uint32 head;
   uint32 tail;
   uint32 count;
   uint32 total;
   PageListNode nodes[ NODES_PER_FIRST_PAGE ];  
};
/* assert sizeof(struct _PageList) == PageSize */

struct _PageListOverflow
{
   /* 
    * One could actually look at this as a complete page of nodes, but where nodes[0] is special 
    * and contains a pointer to the next physical page.  However, since I'd rather not special 
    * case nodes[0], I've actually inlined the nextPage pointer, make nodes[0] a regular node.
    */
   PhysicalAddress nextPage;
   uint32 padding;
   PageListNode nodes[ NODES_PER_PAGE ];
} PageListOverflow;

ErrorCode pageListCreate(PageListId *listId, uint32 offsetInFirstPage)
{
   ErrorCode ec = ErrorBadParam;
   PageList list;
   
   if( listId )
   {
      /* enter kernel mode? */
      /* initially allocate to the kernel heap */
      ec = pagerAllocate( pagerHeapKernel, 1, (Pointer*)&list );
      if( ec == ErrorNoError )
      {
         int i;
         
         /* initialize the page! */
         list->nextPage = NULL;
         list->head = 0;
         list->tail = 0;
         list->count = 0;
         list->total = NODES_PER_FIRST_PAGE;
         
         /* link all the existing nodes already */
         for( i = 0; i < list->total - 1; i++ )
         {
            list->nodes[i].next = i+1;
            list->nodes[i].data = NULL;
         }
         /* ensure the final one points to special value - will spawn a realloc once used */
         list->nodes[i].next = PAGE_LIST_NO_NEXT;
         list->nodes[i].data = NULL;
         
         /* and return the physical page pointer */
         pagerGetPhysical( list, (Pointer*)&listId );
         
         /* free the linearly mapped page in the kernel heap, but don't 
          * deallocate it (it should still be removed from the pager 
          * free stack
          */
         pagerUnmap( list );
      }      
   }
}

ErrorCode pageListMap(PageListId id, PageList *handle)
{
   /* find enough contiguous pages for mapped(id)->totalPages & */
   /* map them into place, or just map the head for now? */
   /* return the linear pointer that begins the structure */
}

ErrorCode pageListUnmap(PageListId id)
{
}

ErrorCode pageListDestroy(PageList *handle)
{
}

ErrorCode pageListDestroyById(PageListId listId)
{
}

/** could remap handle, hense pointer to pointer */
ErrorCode pageListAdd(PageList *handle, Pointer data)
{
   ErrorCode ec = ErrorNoError;
   
   if( handle )
   {
      uint32 nextAvailable;
      
      if( (*handle)->nodes[ (*handle)->tail ].next == PAGE_LIST_NO_NEXT )
      {
         /* (*handle) may be updated/moved due to this call */
         /** @TODO ec = _pageListGrow( handle ); */
         
         /* not sure how to handle... */
         assert( ec == ErrorNoError );
      }
      
      /* map next available node to end, and update tail */
      nextAvailable = (*handle)->nodes[ (*handle)->tail ].next;
      (*handle)->nodes[ nextAvailable ].data = data;
      (*handle)->nodes[ nextAvailable ].next = PAGE_LIST_NO_NEXT;
      (*handle)->tail = nextAvailable;
   }
   else
   {
      ec = ErrorBadObject;
   }
}

/** could remap handle, hense pointer to pointer */
ErrorCode pageListRemove(PageList *handle, Pointer data)
{
}

/* ndk - [ messageQueue.c ]
 *
 * Basic message queue class for IPC
 *
 * (c)1996-2007 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "messageQueue.h"
//#include "semaphore.h"  // @TODO NON-LOCAL
//#include "mutex.h"      // @TODO NON-LOCAL
#include "pager.h"
#include <task.h>
#include <console.h>
#include <stdarg.h>
#include <core/pageBasedList.h>
#include <core/mutex.h>
#include <core/semaphore.h>

struct _MessageQueue
{
   //uint32 length; // irrelevant, as it's in the semaphore?
   //uint32 remaining; // same as above? "
   
   /* 
    * can't place the actual Mutex in here... need some way to convert 
    * physical to linear quickly
    */
   MutexId queueSync;
   SemaphoreId queueSem;
};

ErrorCode messageQueueCreate(MessageQueueId *queueId, uint32 size)
{
   ErrorCode ec = ErrorBadParam;
   MessageQueue queue;
   
   /*
   // assume kernel code/data/stack descriptors (task gate?)
   //taskEnterKernel();
   
   if( queueId )
   {
      // initially allocate to the kernel heap
      ec = pagerAllocate( pagerHeapKernel, 1, (Pointer*)&queue );
      if( ec == ErrorNoError )
      {
         // initialize the page!
         //queue->queueSync = NULL;
         //queue->queueSem = NULL;
         queue->numMessages = 0;
         queue->numWaitingTasks = 0;
         queue->messageOverflow = NULL;
         queue->taskOverflow = NULL;
         
         /* and return the physical page pointer */
         pagerGetPhysical( queue, (Pointer*)&queueId );
         
         /* free the linearly mapped page in the kernel heap, but don't 
          * deallocate it (it should still be removed from the pager 
          * free stack
          * /
         pagerUnmap( queue );
      }
   }
   */
   return ec;
}

ErrorCode messageQueueMap(MessageQueueId queueId, MessageQueue *msgq)
{
   ErrorCode ec;
   
   ec = pagerMap( pagerHeapApps, queueId, (Pointer*)msgq );
   /** @TODO: also map in overflow pages, if necessary? */
   
   return ec;
}

ErrorCode messageQueueSend(MessageQueue mq, Pointer message)
{
   ErrorCode ec = ErrorNoError;
   Pointer *messageLoc;

   /*
   //expandQueueIfNecessary();   
   if( mq->messageOverflow )
   {
      MessageOverflow overflow = (MessageOverflow)mq->messageOverflow;
      
      /* get correct overflow page
      while(overflow->overflow)
      {
         overflow = overflow->overflow;
      }
      messageLoc = &overflow->messages[++overflow->numMessages];
   }
   else
   {
      messageLoc = &mq->messages[++mq->numMessages];
   }
   
   *messageLoc = message;
   */
   
   return ec;
}

ErrorCode messageQueuePeek(MessageQueue mq, Pointer *message)
{
   ErrorCode ec = ErrorNoError;
   Pointer *messageLoc;

   /*
   //expandQueueIfNecessary();   
   if( mq->messageOverflow )
   {
      MessageOverflow overflow = (MessageOverflow)mq->messageOverflow;
      
      /* get correct overflow page 
      while(overflow->overflow)
      {
         overflow = overflow->overflow;
      }
      messageLoc = &overflow->messages[overflow->numMessages];
   }
   else
   {
      messageLoc = &mq->messages[mq->numMessages];
   }
   
   /* this isn't correct!  This will make a LIFO queue...! 
   *message = *messageLoc;
   */
   
   return ec;
}

ErrorCode messageQueueReceive(MessageQueue mq, Timeout to, Pointer *message)
{
}

ErrorCode messageQueueDestroy(MessageQueue *mq)
{
}

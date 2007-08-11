/* ndk - [ semaphore.c ]
 *
 * Routines for implementing semaphores
 *
 * (c)2007 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <core/semaphore.h>
#include <core/task.h>

struct _Semaphore
{
   uint32 value;
   //Mutex mutex;   // needed?  Or simply cli/sti these functions?
   Task waitingTasks[ (4096 - sizeof(uint32)) / sizeof(Task) ];
};

ErrorCode semaphoreCreate(SemaphoreId *semaphoreId, SemaphoreType type, uint32 initial)
{
}

ErrorCode semaphoreMap( SemaphoreId semId, Semaphore *sem )
{
}

ErrorCode semaphoreUnmap( SemaphoreId semId )
{
}

ErrorCode semaphoreUp(Semaphore semaphore)
{
}

ErrorCode semaphoreDown(Semaphore semaphore, Timeout timeout)
{
}

ErrorCode semaphoreDestroy(Semaphore *semaphore)
{
}

ErrorCode semaphoreDestroyById(SemaphoreId *semaphore)
{
}

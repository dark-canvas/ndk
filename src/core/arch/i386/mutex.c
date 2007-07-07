/* ndk - [ mutex.c ]
 *
 * Routines for implementing mutual exclusion
 *
 * (c)2007 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <core/mutex.h>
#include <core/task.h>

struct _Mutex 
{
   MutexType type;
   Boolean locked;
   Task owner;
   Task waitingTasks[ (4096 - sizeof(MutexType) - sizeof(Boolean) - sizeof(Task)) / sizeof(Task) ];
};

ErrorCode mutexCreate(MutexId *mutex, MutexType type)
{
}

ErrorCode mutexMap(MutexId mutexId, Mutex *mutex)
{
}

ErrorCode mutexUnmap(Mutex *mutex)
{
}

ErrorCode mutexLock(Mutex mutex, Timeout timeout)
{
}

ErrorCode mutexUnlock(Mutex mutex)
{
}

ErrorCode mutexDestroy(Mutex *mutex)
{
}

ErrorCode mutexDestroyById(MutexId *mutex)
{
}

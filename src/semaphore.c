/* ndk - [ semaphore.c ]
 *
 * Routines for implementing semaphores
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <semaphore.h>
#include <memory.h>
#include <task.h>
#include <mutex.h>
#include <list.h>

struct _Semaphore
{
	uint32 value;
	List waitingTasks;
	Mutex mutex;			// to syncronize operations on this semaphore
};

ErrorCode semaphoreCreate(Semaphore *semaphore, SemaphoreType type, uint32 initial)
{
	Semaphore sem = (Semaphore)malloc(sizeof(struct _Semaphore));

	sem->value = initial;
	listCreate(&(sem->waitingTasks));
	mutexCreate(&(sem->mutex), MutexTypeFIFO);

	*semaphore = sem;
	return ErrorNoError;
}

ErrorCode semaphoreUp(Semaphore semaphore)
{
	uint32 length;

	mutexLock(semaphore->mutex, TimeoutInfinite);

	semaphore->value++;

	// semaphore has been raised... check to see if someone wants it!
	listGetLength(semaphore->waitingTasks, &length);
	if(length != 0)
	{
		Task task;
		/* TODO: implement these?
		switch(mutex->type) {
			case MutexTypeFIFO:
			case MutexTypePriority:
		}
		*/
		if(listGetFirst(semaphore->waitingTasks, (void**)&task) == ErrorNoError)
		{
			listRemove(semaphore->waitingTasks, (void*)task);
			taskSetState(task, TaskStateAlive);
		}
		else
		{
			consoleOut("No one waiting on this semaphore? %x\n", semaphore);
		}
	}

	mutexUnlock(semaphore->mutex);

	return ErrorNoError;
}

ErrorCode semaphoreDown(Semaphore semaphore, Timeout timeout)
{
	ErrorCode err = ErrorNoError;
	Task task;

	mutexLock(semaphore->mutex, TimeoutInfinite);

	if(semaphore->value)
	{
		semaphore->value--;
	}
	else
	{
		TaskState state;

		taskGetCurrent(&task);
		listAddBack(semaphore->waitingTasks, task);

		/*
		 * this will tell the task to wait the specified timeout...
		 * if the other thread unlocks the mutex, and this task is
		 * waiting on it, it will set the task into an Alive state,
		 * otherwise, we'll enter the TimedOut state
		 */
		taskSetTimeout(task, timeout);
		taskForceSwitch();
		taskGetState(task, &state);
		listRemove(semaphore->waitingTasks, task);
		switch(state)
		{
			case TaskStateTimedOut:
				taskSetState(task, TaskStateAlive);
				err = ErrorTimedOut;
				break;
			case TaskStateAlive:
				semaphore->value--;
				break;
		}
	}

	mutexUnlock(semaphore->mutex);

	return err;
}

ErrorCode semaphoreDestroy(Semaphore *semaphore)
{
	listDelete(&( (*semaphore)->waitingTasks ) );
	mutexDestroy(&( (*semaphore)->mutex ) );
	free(*semaphore);

	*semaphore = 0;
	return ErrorNoError;
}

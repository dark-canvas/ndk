/* ndk - [ messageQueue.c ]
 *
 * Basic message queue class for IPC
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "messageQueue.h"
#include "expandingQueue.h"
#include "semaphore.h"
#include "queue.h"

struct _MessageQueue
{
	union
	{
		ExpandingQueue expanding;
		Queue limited;
		void *queue;
	} queue;

	uint32 size;

	// general purpose get/put routines that *should* allow an
	// object oriented approach to the queues (ie, allow us to
	// transparently use either a return or expanding queue)
	ErrorCode (*get)(void *queue, void **message);
	ErrorCode (*put)(void *queue, void *message);

	Semaphore sem;
};

ErrorCode messageQueueCreate(MessageQueue *msgq, uint32 size)
{
	MessageQueue mq = (MessageQueue)malloc(sizeof(struct _MessageQueue));
	
	if(size)
	{
		// create queue
		mq->get = (ErrorCode (*)(void*,void **))queueGet;
		mq->put = (ErrorCode (*)(void*,void *)) queueAdd;
	}
	else
	{
		// create expanding queue (ie, has no size)
		mq->get = (ErrorCode (*)(void*,void **))expandingQueueGet;
		mq->put = (ErrorCode (*)(void*,void *)) expandingQueueAdd;
	}
	mq->size = size;
	
	semaphoreCreate(&(mq->sem), SemaphoreTypeFIFO, 0);
	
	*msgq = mq;
	
	return ErrorNoError;
}

ErrorCode messageQueueSend(MessageQueue mq, void *message)
{
	ErrorCode ec = ErrorNoError;

	ec = mq->put((void*)mq->queue.queue, message);

	if(ec == ErrorNoError)
	{
		ec = semaphoreUp(mq->sem);
	}

	return ec;
}

ErrorCode messageQueueReceive(MessageQueue mq, Timeout to, void **message)
{
	ErrorCode ec;

	ec = semaphoreDown(mq->sem, to);
	if(ec == ErrorNoError)
	{
		ec = mq->get((void*)mq->queue.queue, message);
	}

	return ec;
}

ErrorCode messageQueueDestroy(MessageQueue *mq)
{
	if((*mq)->size)
	{
		queueDestroy(&((*mq)->queue.limited));
	}
	else
	{
		expandingQueueDestroy( &((*mq)->queue.expanding) );
	}
	semaphoreDestroy(&((*mq)->sem));

	free(*mq);
	*mq = 0;
	
	return ErrorNoError;
}

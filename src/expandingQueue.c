/* ndk - [ expandingQueue.c ]
 *
 * Basic abstract expanding queue class
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

 #include "expandingQueue.h"
 #include <list.h>
 #include <queue.h>

 struct _ExpandingQueue {
	List queues;
	Queue head;
	Queue tail;
	uint32 queueSize;
	uint32 totalSize;
 };

ErrorCode expandingQueueCreate(ExpandingQueue *q, uint32 size)
{
	ExpandingQueue queue;
	Queue firstQueue;

	queue = (ExpandingQueue)malloc(sizeof(struct _ExpandingQueue));
	queue->queueSize = size;
	queueCreate(&firstQueue, size);

	queue->head = firstQueue;
	queue->tail = firstQueue;

	listCreate(&queue->queues);
	listAddBack(queue->queues, firstQueue);

	*q = queue;
	return ErrorNoError;
}

ErrorCode expandingQueueAdd(ExpandingQueue q, Pointer item)
{
	uint32 remaining;

	queueAdd(q->tail, item);
	queueGetRemaining(q->tail, &remaining);

	// if we're run out of queue space, add a new one in...
	if(remaining == 0) {
		Queue next;

		queueCreate(&next, q->queueSize);
		listAddBack(q->queues, next);

		q->tail = next;
	}

	return ErrorNoError;
}

ErrorCode expandingQueueGet(ExpandingQueue q, Pointer *item)
{
	uint32 remaining;

	queueGet(q->head, item);
	queueGetRemaining(q->head, &remaining);

	// if we've gotten rid of everything in the head, advance to the next,
	// unless there are none left
	if(remaining == q->queueSize && (q->head != q->tail)) {
		listRemove(q->queues, q->head);

		// deallocate it
		queueDestroy(&q->head);

		// and get the next one
		listGetFirst(q->queues, (Pointer*)&q->head);
		if(q->head == NULL) q->head = q->tail;
	}

	return ErrorNoError;
}

// returns what!?
ErrorCode expandingQueueGetSize(ExpandingQueue q, uint32 *size)
{
	return ErrorNoError;
}

ErrorCode expandingQueueDestroy(ExpandingQueue *q)
{
	// destroy all queues in the list

	// destroy the list
	listDelete(&((*q)->queues));

	// and this queue
	free(*q);
	*q = NULL;

	return ErrorNoError;
}

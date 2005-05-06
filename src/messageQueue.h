/* ndk - [ messageQueue.h ]
 *
 * Basic message queue class for IPC
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

/**
 * @defgroup MessageQueue messageQueue.h: Basic message queue class
 * @ingroup core
 *
 * This file defines a interface for working with message queues
 */
/** @{ */

#ifndef __ndk_messageQueue_h__
#define __ndk_messageQueue_h__

#include <errorCodes.h>
#include <types.h>

typedef struct _MessageQueue *MessageQueue;

ErrorCode messageQueueCreate(MessageQueue *msgq, uint32 size);
ErrorCode messageQueueSend(MessageQueue mq, Pointer message);
ErrorCode messageQueuePeek(MessageQueue mq, Pointer *message);
ErrorCode messageQueueReceive(MessageQueue mq, Timeout to, Pointer *message);
ErrorCode messageQueueDestroy(MessageQueue *mq);

#endif

/** @} */

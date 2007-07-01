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

#ifndef __ndk_localMessageQueue_h__
#define __ndk_localMessageQueue_h__

#include <errorCodes.h>
#include <types.h>

typedef struct _LocalMessageQueue *LocalMessageQueue;
typedef struct _Message *Message;

typedef enum _MessageReturnPath
{
   MessageReturnNone,
   MessageReturnLocalQueue,
   MessageReturnRemoteQueue,
} MessageReturnPath;

typedef ErrorCode(*MessageDestroyFunction) (Message msg);

ErrorCode localMessageQueueCreate(LocalMessageQueue *msgq, uint32 size);
ErrorCode localMessageQueueSend(LocalMessageQueue mq, Pointer message);
ErrorCode localMessageQueuePeek(LocalMessageQueue mq, Pointer *message);
ErrorCode localMessageQueueReceive(LocalMessageQueue mq, Timeout to, Pointer *message);
ErrorCode localMessageQueueDestroy(LocalMessageQueue *mq);

/** TODO: implement below... */
ErrorCode messageCreate(Message * msg, MessageDestroyFunction destroy, 
                        MessageReturnPath returnPath, LocalMessageQueue responseQueue, /** @TODO make pointer? generic? */
                        uint32 code, uint32 numArgs, ...);
ErrorCode messageGetArgument(Message msg, uint32 num, Pointer *arg);
ErrorCode messageGetArgumentCount(Message msg, uint32 *total);
ErrorCode messageGetArgumentList(Message msg, Pointer *top, uint32 *total);
ErrorCode messageGetCode(Message msg, uint32 *code);
ErrorCode messageRespond(Message source, Message response);
ErrorCode messageDestroy(Message * msg);

#endif

/** @} */

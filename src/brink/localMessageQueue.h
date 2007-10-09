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

typedef struct _MessageParam
{
   Pointer address;
   PointerType size;
} MessageParam;

#define MessageParamInteger( x ) &x, sizeof(PointerType)
#define MessageParamPointer( x ) &x, sizeof(Pointer)
#define MessageParamType( x, t ) &x, sizeof(t)
#define MessageParamString( x )   x, strlen(x)

typedef ErrorCode(*MessageDestroyFunction) (Message msg);

ErrorCode localMessageQueueCreate(LocalMessageQueue *msgq, uint32 size);
ErrorCode localMessageQueueSend(LocalMessageQueue mq, Pointer message);
ErrorCode localMessageQueuePeek(LocalMessageQueue mq, Pointer *message);
ErrorCode localMessageQueueReceive(LocalMessageQueue mq, Timeout to, Pointer *message);
ErrorCode localMessageQueueDestroy(LocalMessageQueue *mq);

#define MESSAGE_MAX_SIZE   (65536)

typedef PointerType MessageId;
/**
 * Messages are limited to 16kb (4 pages, on x86).  This should be more then enough 
 * room for a decent sized message! 
 */
ErrorCode messageCreate(MessageId *msgId, MessageDestroyFunction destroy, 
                        MessageReturnPath returnPath, LocalMessageQueue responseQueue, /** @TODO make pointer? generic? */
                        uint32 messageSenderId, uint32 code, uint32 numArgs, ...);
ErrorCode messageMap( MessageId msgId, Message *msg );
ErrorCode messageGetSize(Message msg, uint32 num, uint32 *arg);
ErrorCode messageGetArgument(Message msg, uint32 num, Pointer *arg);
ErrorCode messageGetArgumentPointer(Message msg, uint32 num, Pointer *arg);
ErrorCode messageGetArgumentCount(Message msg, uint32 *total);
//ErrorCode messageGetArgumentList(Message msg, Pointer *top, uint32 *total);
ErrorCode messageGetCode(Message msg, uint32 *code);
ErrorCode messageRespond(Message source, Message response);
ErrorCode messageDestroy(Message * msg);

#endif

/** @} */

/* ndk - [ task.h ]
 *
 * Interface for creating/controlling tasks
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

/**
 * @defgroup Task task.h: Task/Process operations
 * @ingroup core
 *
 * This file defines the portable interface to the platforms timer hardware.
 */
/** @{ */

#ifndef __ndk_tss_h__
#define __ndk_tss_h__

// TODO: all this crap has to be made portable... move to task.c in arch!!!

#include "ndk.h"
#include "gdt.h"
#include "idt.h"
#include "pager.h"
#include "array.h"
#include "descgate.h"
#include <errorCodes.h>
#include <types.h>

// new API!
typedef enum _TaskType
{
	TaskTypeOS = 0,
	TaskTypeUser
} TaskType;

typedef enum _TaskState
{
	TaskStateDead,
	TaskStateAlive,
	TaskStateWaiting,
	TaskStateTimedOut
} TaskState;

typedef enum _TaskWaitingOn
{
	TaskWaitingOnMutex,
	TaskWaitingOnSemaphore,
	TaskWaitingOnDelay
} TaskWaitingOn;

typedef struct _Task* Task;

//extern Task currentTask;
//extern Task firstTask;

/**
 * Create a new task/process
 *
 * @param task  The handle for the newly created task
 * @param entry The entry point of this new process
 * @param type  The type of process to create
 * @param priority The priority of this task
 */
ErrorCode taskCreate(Task *task,
                     //Task parent,
                     //uint8 *name,
                     void (*entry)(void *),
                     void *argument,
                     TaskType type,
                     uint32 stackSize,
                     uint8  priority);

/**
 * Delete a task, pre-empting it if currently running
 *
 * @param task The handle for the task to delete
 */
ErrorCode taskDelete(Task *task);

/**
 * Returns the task structure of the currently executing task
 *
 * @param task The task structure of the currently active task
 */
ErrorCode taskGetCurrent(Task *task);

ErrorCode taskGetState(Task task, TaskState *state);

ErrorCode taskSetState(Task task, TaskState state);

/**
 * Returns the task structure of the first active task created
 *
 * @param task The first active task structure
 */
ErrorCode taskFirst(Task *task);

/**
 * Returns the next task structure after the task structure
 * pointed to by 'this'.
 *
 * @param this The task structure to start from
 * @param next The task structure after this is returned in 'next'
 */
ErrorCode taskNext(Task current, Task *next);

/**
 * Delay the currently active task a set number of milliseconds
 *
 * @param ms The number of milliseconds to delay
 */
ErrorCode taskSetTimeout(Task task, Timeout to);
//ErrorCode taskDelay(uint32 ms);

// NOTE: these should, perhaps, be private?  If they're public then
// mutex and semaphore can be made platform independant... but should
// they be public?
ErrorCode taskSetWaiting(Task task, TaskWaitingOn type, Pointer item);

ErrorCode taskSetTimeout(Task task, Timeout timeout);

/**
 * Force a task script operation to occur.  This will preempt the
 * current task and call the task scheduler to select a new task.
 */
ErrorCode taskForceSwitch(void);

/**
 * Will output (in decently readable terms) the current stack.
 * To be used to exception handlers to print a reset log.
 */
ErrorCode taskPrintStackTrace(Task task);

/**
 * Get the current position on the stack for a specified
 * task.
 */
ErrorCode taskGetStackPointer(Task task, Pointer *ptr);

/**
 * Get the base of the stack segment for this task
 */
ErrorCode taskGetStackBase(Task task, Pointer *ptr);

/**
 * Get the size of the task.
 */
ErrorCode taskGetStackSize(Task task, uint32 *size);

/**
 * Returns the direction that the stack increments.
 *
 * @param direction Will return -1 or +1
 */
ErrorCode taskGetStackDirection(uint32 *direction);

#endif

/** @} */

/* ndk - [ task.c ]
 *
 * This file encompasses the ndk multitasking
 * code.  This code is currently being revamped
 * and will, eventually, be ported to an rZero
 * module to boot-time interchangeability.
 *
 * Implementation of /src/task.h
 *
 * Please see:
 *   /doc/commonTaskStructure.kwd
 *
 * (c)2002 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "task.h"
#include <malloc.h>
#include <pmode.h>
#include <timer.h>

#define TASK_FLAG_IOMAP  (1)

#define TASK_TYPE_KERNEL (0)
#define TASK_TYPE_USER   (1)
#define TASK_TYPE DAEMON (2)

#define TASK_EXECUTING   (0)
#define TASK_READY       (1)
#define TSAK_BUSY        (2)
#define TASK_WAITING     (3)

// Possible Flags for taskNew
#define TASK_P0          (1)
#define TASK_IOMAP       (1 << 1)
//                       (1 << 2)
//                       (1 << 3)
//                       (1 << 4)
//                       (1 << 5)
//                       (1 << 6)
//                       (1 << 7)
//                       (1 << 8)

/* TSS definition */
typedef struct {        /* TSS for 386+ */
  long  link,
        esp0,
        ss0,
        esp1,
        ss1,
        esp2,
        ss2,
        cr3,
        eip,
        eflags,
        eax,
        ecx,
        edx,
        ebx,
        esp,
        ebp,
        esi,
        edi,
        es,
        cs,
        ss,
        ds,
        fs,
        gs,
        ldtr;
  short trace,
        io_map_addr;
} TSS __attribute__ ((packed));

typedef struct {        /* TSS for 386+ */
  long  link,
        esp0,
        ss0,
        esp1,
        ss1,
        esp2,
        ss2,
        cr3,
        eip,
        eflags,
        eax,
        ecx,
        edx,
        ebx,
        esp,
        ebp,
        esi,
        edi,
        es,
        cs,
        ss,
        ds,
        fs,
        gs,
        ldtr;
  short trace,
        io_map_addr;
  char  io_map[8192];
} TSSWithIOMap __attribute__ ((packed));

typedef struct {
  char port[8192];
} IOMap __attribute__ ((packed));

struct _Task {
  //long  driverSpecific[4];
  //union {
  //  TSSWithIOMap *withIO;
  //  TSS *withoutIO;
  //} tss;
  long  tss;
  short selector;
  short null;
  long  uid;
  long  gid;
  char  flags;
  long  startingTick;
  long  totalBusyTicks;
  long  totalWaitTicks;
  long  totalExecTicks;
  long  totalTimesActive;
  // stuff above here may not be populated by taskCreate() yet!
  long  next;
  void (*entry)(void*);
  void *argument;
  TaskState state;
  TaskType type;
  Timeout timeout;
  uint32 stackSize;
  uint8 priority;
} /*_Task __attribute__ ((packed))*/;


Task currentTask = NULL;
Task firstTask = NULL;

TSS mainTss;
struct _Task mainTask;

// private functions...
static void taskCommonEntry(void);
static void taskScheduler(void *arg);
static ErrorCode taskGetEntry(Task task, void (**entry)(void*));
static ErrorCode taskGetArgument(Task task, void **argument);
static Boolean taskIsBusy(Task task);
static Task taskGetNext(Task from);
static short taskGetSelector(Task from);
static void taskFillTSSApp(TSS *tss, long eip, long p0_esp, long p3_esp);
static void taskFillTSSOS(TSS *tss, long eip, long p0_esp);
static void taskAdd(Task task, TSS *tss);

static Timer taskTimer;

// public functions...
ErrorCode taskInit(void) {
	mainTss.ldtr = 0;
	mainTss.fs = mainTss.gs = 0;
	mainTss.ds = mainTss.es = SEL_P0_DATA;
	mainTss.ss = SEL_P0_STACK;
	mainTss.cs = SEL_P0_CODE;
	mainTss.eflags = 0x202L | 1 << 18;  // IOPL0, STI, Alignment Check
	mainTss.esp = 0;
	mainTss.eip = 0;
	mainTss.cr3 = getCR3();

	consoleOut("adding main task\n");
	mainTask.type = TaskTypeOS;
	mainTask.state = TaskStateAlive;
	mainTask.priority = 0;
	mainTask.timeout = 0;
	taskAdd(&mainTask, &mainTss);
	//consoleOut("Task Main: 0x%x\n", task[0].selector);

	//consoleOut("CR3: 0x%x\n", getCR3());

	//consoleOut("Loading TR\n");
	loadTaskReg(mainTask.selector);

	// every 10ms, or 100 times per second
	// 5ms == 200 times per second?
	timerCreate(&taskTimer, 10, taskScheduler, NULL);
	consoleOut("Got timer %x for task scheduler\n", taskTimer);
	timerSetRepeat(taskTimer, True);
	consoleOut("Start timer\n");
	timerStart(taskTimer);

	return ErrorNoError;
}

/** TODO: stackSize references p0 or p3 or both stacks? */
ErrorCode taskCreate(Task *task,
                     void (*entry)(void *),
                     void *argument,
                     TaskType type,
                     uint32 stackSize,
                     uint8 priority) {
	Task newTask;
	TSS *tss;
	IOMap *iomap;
	void *p0_stack, *p3_stack;

	newTask = (Task  )malloc(sizeof(struct _Task));
	tss     = (TSS  *)malloc(sizeof(TSS));

	newTask->entry = entry;
	newTask->argument = argument;
	newTask->type = type;
	newTask->state = TaskStateAlive;
	newTask->stackSize = stackSize;	// p0 or p3 stack!?
	newTask->priority = priority;
	newTask->timeout = 0;

	// p0 stack always 4kb?
	p0_stack = (void *)malloc(4096);
	switch(type) {
		case TaskTypeUser:
			p3_stack = (void *)malloc(stackSize);
			//((long*)p3_stack)[(stackSize/4)-1] = (long)argument;
			taskFillTSSApp(tss, (long)taskCommonEntry, (long)p0_stack + 4096,
			                           (long)p3_stack + stackSize);
			break;
		case TaskTypeOS:
			//((long*)p0_stack)[1024-1] = (long)argument;
			memset(p0_stack, 0x11, 4096);
			taskFillTSSOS(tss, (long)taskCommonEntry, (long)p0_stack + 4096);
			break;
	}

	*task = newTask;
	taskAdd(*task, tss);

	return ErrorNoError;
}

ErrorCode taskDelete(Task *task) {
	return ErrorNotImplemented;
}

ErrorCode taskGetCurrent(Task *task) {
	*task = currentTask;
	return ErrorNotImplemented;
}

ErrorCode taskGetState(Task task, TaskState *state) {
	*state = task->state;
	return ErrorNoError;
}

ErrorCode taskSetState(Task task, TaskState state) {
	task->state = state;
	return ErrorNoError;
}

// TODO: remove or private?
ErrorCode taskFirst(Task *task) {
	return ErrorNotImplemented;
}

// TODO: remove or private?
ErrorCode taskNext(Task current, Task *next) {
	return ErrorNotImplemented;
}

ErrorCode taskSetTimeout(Task task, Timeout to) {
	uint32 currentTicks;
	uint32 frequency;
	//Task task;
	//taskGetCurrent(&task);

	timerGetTicks(&currentTicks);
	timerGetFreq(&frequency);

	// when timerGetTicks() >= this value, the task will become active again
	if(to == TimeoutInfinite)
	{
		task->timeout = TimeoutInfinite;
	}
	else
	{
		task->timeout = currentTicks + (to * frequency / 1000);
	}
	task->state = TaskStateWaiting;
	//task->waitingOn = TaskWaitingDelay;
	//task->delayMs = ms;

	// ideally, force a task switch here!

	return ErrorNoError;
}

ErrorCode taskForceSwitch(void)
{
	consoleOut("Forcing task switch!\n");
	__asm__("int $0x20");
}

// private functions...
static void taskFillTSSApp(TSS *tss, long eip, long p0_esp, long p3_esp) {
  tss->ldtr = 0;
  tss->fs = tss->gs = SEL_P3_DATA | 3;
  tss->ds = tss->es = SEL_P3_DATA | 3;
  tss->ss = SEL_P3_STACK | 3;
  tss->cs = SEL_P3_CODE | 3;
  /*
  tss->fs = tss->gs = SEL_P0_DATA;
  tss->ds = tss->es = SEL_P0_DATA;
  tss->ss = SEL_P0_STACK;
  tss->cs = SEL_P0_CODE;
  */
  tss->eflags = 0x00000202L; //| 1 << 18;  // IOPL=0, STI, Alignment Check
  tss->esp = /*p0_esp;*/p3_esp;
  tss->eip = eip;
  tss->cr3 = getCR3();

  tss->esp0 = p0_esp;
  tss->ss0 = SEL_P0_STACK;

  tss->link = 0;
}

static void taskFillTSSOS(TSS *tss, long eip, long p0_esp) {
  tss->ldtr = 0;
  tss->fs = tss->gs = SEL_P0_DATA;
  tss->ds = tss->es = SEL_P0_DATA;
  tss->ss = SEL_P0_STACK;
  tss->cs = SEL_P0_CODE;
  /*
  tss->fs = tss->gs = SEL_P0_DATA;
  tss->ds = tss->es = SEL_P0_DATA;
  tss->ss = SEL_P0_STACK;
  tss->cs = SEL_P0_CODE;
  */
  tss->eflags = 0x00000202L; //| 1 << 18;  // IOPL=0, STI, Alignment Check
  tss->esp = p0_esp;
  tss->eip = eip;
  tss->cr3 = getCR3();

  tss->esp0 = p0_esp;
  tss->ss0 = SEL_P0_STACK;

  tss->link = 0;
}

static long taskFindEmptySelector(void) {
  // find first empty GDT entry (remember, GDT entry 0
  // is zero, but we don't want to use it, hense the 2)
  return arrayFindNthEmptyElement(&GDT, 2);
}

static long taskCreateSelector(Task task) {
  int selectorIndex = taskFindEmptySelector();

  task->selector = selectorIndex * 8;

  createDescriptor(&GDT, selectorIndex, task->tss, sizeof(TSS), D_TSS);
}

static void taskAdd(Task task, TSS *tss) {
  Task llTask;

  consoleOut("adding task %x ", task);

  task->tss = (long)tss;
  taskCreateSelector(task);

  consoleOut("with selector %x\n", task->selector);

  if(firstTask == NULL) {
    consoleOut("firstTask is null\n");
    firstTask = (Task)task;
    currentTask = (Task)task;
    return;
  }

  llTask = firstTask;
  while(llTask->next != NULL) llTask = (Task)llTask->next;
  llTask->next = (long)task;

  return;
}

static void taskCreateTaskGate(Task task, TSS *tss) {
  Task llTask;
  int selectorIndex;

  task->tss = (long)tss;
  taskCreateSelector(task);	// create selector in GDT

  //selectorIndex = 128;
  //task->selector = selectorIndex * 8;
  createGate(&IDT, 128, 0x0, task->selector | 3, D_TASK + D_DPL3);

  /* do not add take gate to linked list!!!
  if(firstTask == NULL) {
    firstTask = (Task *)task;
    currentTask = (Task *)task;
    return;
  }

  llTask = firstTask;
  while(llTask->next != NULL) llTask = (Task *)llTask->next;
  llTask->next = (long)task;
  */

  return;
}

static Boolean taskIsBusy(Task task) {
/*
  char *desc;
  int temp;
  Boolean isBusy = False;

  // check to see if current task's busy bit is set
  desc  = (char *)arrayElementAt(&GDT, task->selector / 8);
  desc += 5;
  temp  = *desc;
  // if the descriptor says its busy... it's busy, regardless of
  // what the task state is
  if(temp & 2)
  {
    isBusy = True;
  }
  else
  {
    // otherwise check the actual task state
    switch(task->state)
	 {
	   case TaskStateWaiting:
		case TaskStateDead:
		  isBusy = True;
		  break;
	 }
  }

  return isBusy;
*/
  char *desc;
  int temp;

  /* check to see if current task's busy bit is set */
  desc  = (char *)arrayElementAt(&GDT, task->selector / 8);
  desc += 5;
  temp  = *desc;
  if(temp & 2) return 1;
  else return 0;
}

static Task taskGetNext(Task from) {
	return (Task)from->next;
}

static short taskGetSelector(Task from) {
	return from->selector;
}

/*
int taskNew(void *taskAddr, void *args, long flags) {
  char *newMem;
  TSS *tss;
  IOMap *iomap;
  Task task;
  void *p0_stack, *p3_stack;

  if(flags & TASK_IOMAP) {
    //newMem = (char  *)memoryAllocPages(4);
    newMem = (char *)malloc(4096*4);
    tss    = (TSS   *)(newMem);
    iomap  = (IOMap *)(newMem + sizeof(TSS));
    task   = (Task   )(newMem + sizeof(TSSWithIOMap));
  } else {
    newMem = (char *)malloc(4096);
    tss    = (TSS  *)(newMem);
    task   = (Task  )(newMem + sizeof(TSS));
  }

  p0_stack = (void *)malloc(4096);

  if(flags & TASK_P0)
    taskFillTSSOS(tss, (long)taskAddr, (long)p0_stack + 4096);
  else {
    // allocate p3 stack... (is this needed?  Or will the task allocate its own?)
    p3_stack = (void *)malloc(4096);
    taskFillTSSApp(tss, (long)taskAddr, (long)p0_stack + 4096,
                                        (long)p3_stack + 4096);
  }
  _taskCreate(task, tss);
  return 0;
}
*/

static ErrorCode taskGetEntry(Task task, void (**entry)(void*)) {
	*entry = task->entry;
	return ErrorNoError;
}

static ErrorCode taskGetArgument(Task task, void **argument) {
	*argument = task->argument;
	return ErrorNoError;
}

static void taskCommonEntry(void) {
  Task task;
  void (*entry)(void*);
  void *arg;

  taskGetCurrent(&task);
  taskGetEntry(task, &entry);
  taskGetArgument(task, &arg);

  consoleOut("taskCommonEntry: %8x\n", task);

  entry(arg);

  consoleOut("taskCommonEntry: %8x done\n", task);
  while(1);		// TODO: replace this with removal of this task!!!

  taskDelete(&task);
  taskForceSwitch();
}

static int switching = 0;

static void taskScheduler(void *arg) {
	// use a shitty mutex here 'switching'... can't use a real
	// mutex, as it will cause task switches, which is what this
	// function takes care of! :)

	asm("cli");
	if(switching)
	{
		consoleOut("ns\n");
		return;
	}
	switching = 1;
	asm("sti");

	/* if there's 0 or 1 task, no need to cycle */
	if(firstTask == NULL ||
		taskGetNext(firstTask) == NULL)
	{
		switching = 0;
		consoleOut("Not enough tasks to switch\n");
		return;
	}

	/* standard round robin scheduler */
	//consoleOut("jmp from %x\n", currentTask->selector);
	do
	{
	getNextTask:
		currentTask = taskGetNext(currentTask);//(Task)currentTask->next;

		if(currentTask == NULL)
			currentTask = (Task)firstTask;

		// if the tasks is in the waiting state, check to see if it
		// can become active now
		if(currentTask->state == TaskStateWaiting)
		{
			uint32 timerTicks;

			timerGetTicks(&timerTicks);

			if(timerTicks >= currentTask->timeout)
			{
				consoleOut("Bringing waiting task to live %d %d\n", timerTicks, currentTask->timeout);
				currentTask->state = TaskStateTimedOut;
			}
			else
			{
				goto getNextTask;
			}
		}
	}
	while(taskIsBusy(currentTask));

	/* check to see if current task's busy bit is set (just curious... */
	/*
	desc = (char *)arrayElementAt(&GDT, currentTask->selector / 8);
	desc+=5;
	if(*desc & 2) consoleOut("BUSY!\n");
	else consoleOut("N/B\n");
		*/

	//consoleOut("jmp to %x\n", currentTask->selector);
	switching = 0;

	// TODO: make this an assert!
	if((currentTask->state != TaskStateAlive) &&
	   (currentTask->state != TaskStateTimedOut)) consoleOut("Switching to non-active task!\n");
	// this is just a test... regarding my taskGate!!!
	/*
		asm("movl $0xffffffff, %%eax\n"
			"addl $0x1, %%eax\n"
			:
			:
			: "eax");
	*/
	jumpToTSS(taskGetSelector(currentTask));
}

/* ndk - [ ndk.c ]
 *
 * Contains the main source file for the ndk
 * operating system.  This is where the system
 * comes alive!
 *
 * Please see:
 *   /doc/*
 *   /src/*
 *
 * (c)2002 dcipher / neuraldk
 *           www.neuraldk.org
 */

// TODO: these should only be API includes, not arch includes!
#include "multiboot.h"
#include "pic.h"
#include "idt.h"
#include "gdt.h"
#include "task.h"
//#include "vm86.h"
#include "brink/localMutex.h"
#include "rZero.h"
#include "pager.h"
#include "pmode.h"
#include "memory.h"
#include "system.h"
#include "console.h"
#include "descgate.h"
#include "brink/localMessageQueue.h"
#include "objectKernel.h"
#include <core/messageQueue.h>
#include <core/pageBasedList.h>
#include <stddef.h>
#include <object.h>
#include <driver.h>
#include <propDb.h>
//#include <driverManager.h>

#include <objectRDOFF2.h>

// search for VIDINC to make tasks increment video memory again

/* The following are for the multitasking test
 * I can't use local variables, because they're
 * assigned to the stack in C, and I haven't
 * defined separate stacks for each tasks yet ;)
 */
char *videoOne = (char *)0x000B8000 + 0xA0;
char *videoTwo = (char *)0x000B8002 + 0xA0;
char *videoThree = (char *)0x000B8004 + (0xA0 * 11);
char *videoFour = (char *)0x000b8004 + (0xA0 * 12);

#define TASK_STACK_SIZE 4096
#define MAX_TASKS	5

Task task[MAX_TASKS];

//TSS  tss[MAX_TASKS];
char *p0_stack[MAX_TASKS][TASK_STACK_SIZE];
char *p3_stack[MAX_TASKS][TASK_STACK_SIZE];

/*
char *stackOne[TASK_STACK_SIZE];
char *stackTwo[TASK_STACK_SIZE];
char *stackThree[TASK_STACK_SIZE];
Task taskOne, taskTwo, taskMain, taskGateTask;
TSS  tssOne,  tssTwo,  tssMain, tssGateTask;
*/

void jobOne(void);
void jobTwo(void);
void jobGateTask(void);

void temp(void);

int bssCheck;

//char *regPrint = "->   Reg: 0x%x   .\n";
void testTimerFunc(void *arg);

void testTimerFunc(void *arg)
{
   printf("Test Timer Function\n");
}

void idleEntry(void *arg);

void stackTraceTest(void);
void stackTest2(void);

void stackTraceTest(void)
{
   stackTest2();
}

void stackTest2(void)
{
   systemAssert(__LINE__, __FILE__);
}

extern multiboot_info_t *multibootInfo;

void keyHandlerInit(void)
{
   uint8 status;

   printf("creating gate for kbd in IDT 0x%8x\n", &IDT );
   createGate(&IDT, 0x21, (long)int21h_wrapper, SEL_P0_CODE, D_TRAP);
   printf("enable IRQ 1\n");
   picEnableIRQ( 1 );
   
   do
   {
      status = inportb( 0x64 );
      printf("kb status %2x\n", status);
   } while( status & 2 );
   outportb( 0x64, 0xae ); // keyboard enabled
}

/* normal, shifted, ... */

#define SCANCODE_BREAKCODE (0x80)
#define SCANCODE_ESCAPED   (0xE0)

#define KEYBOARD_PORT_READ      (0x60)
#define KEYBOARD_PORT_WRITE     (0x60)
#define KEYBOARD_PORT_CONTROL   (0x64)

typedef enum _KeyMapType
{
   KeyMapNormal,
   KeyMapShifted,
   KeyMapEscaped,
   KeyMapTotal
} KeyMapType;

typedef enum _KeyModifier
{
   KeyModifierNone        = 0,
   KeyModifierShift       = 1,
   KeyModifierAlt         = 2,
   KeyModifierControl     = 4,
   KeyModifierMainMenu    = 8,
   KeyModifierContextMenu = 16,
   KeyModifierEscape      = 32,
} KeyModifier;

typedef struct _KeyMap
{
   uint32 startingCode, endingCode;
   uint32 bytesPerCharacter;
   uint8 *map;
} KeyMap;

typedef struct _KeyPress
{
   KeyModifier modifiers;
   //Boolean keypress; /* or part of the event sent? */
   uint32 keycode;
} KeyPress;

static KeyMap keymaps[KeyMapTotal];
static PageList listeners; /* list of message queues for each listener */

void temporaryKeyHandler(void)
{
   static KeyModifier modifier = KeyModifierNone;
   static KeyMapType keymapType = KeyMapNormal;
   static Boolean keypress;
    
   int keycode = inportb( KEYBOARD_PORT_READ );
   switch( keycode )
   {
      case SCANCODE_ESCAPED:
         keymapType = KeyMapEscaped;
         break;
      
      default:
         keymapType = KeyMapNormal;
         
         if( keycode & SCANCODE_BREAKCODE )
         {
            /* break code, key released */
            keycode & ~SCANCODE_BREAKCODE;
            keypress = False;
         }
         else
         {
            /* make code, key pressed */
            keypress = True;
         }
         // getKey( keycode, keymaps[keymapType] );
         // constructMessage();
         // deliverMessage( );
   }
   
   printf("received key %d escaped %d\n", keycode, keymapType == KeyMapEscaped );
   
   outportb(0x20,0x20);
}

uint32 getKey( uint32 scancode, KeyMap *map )
{
   uint32 keycode = 0, i;
   uint8 *keycodeAddr;
   
   if( scancode >= map->startingCode &&
       scancode <= map->endingCode )
   {
      keycodeAddr = &map->map[ (scancode - map->startingCode) * map->bytesPerCharacter ];
      for( i = 0; i < map->bytesPerCharacter; i++ )
      {
         keycode <<= 8;
         keycode += keycodeAddr[i];
      }
   }
   
   return keycode;
}

void ndkStart(unsigned long magic, unsigned long addr)
{
   /* div by zero test! */
   void (*rZeroFunction) (void *);
   void (*rZeroSetProgress) (long);
   int x = 3, y = 0;
   short *rmIDT = (short *)0x00001000;
   short c;
   long cs, eip;
   long *pages = (long *)0xffc00000;

   int i;
   long progress = 0;

   long linearAddr;
   long physAddr;
   void *temp;

   Pointer mbase, kbase;
   uint32 msize, ksize;

   ErrorCode ec;
   Task splashTask;
   Task idleTask;
   Timer testTimer;
   LocalMutex testMutex;
   MessageQueueId splashQueueId;
   MessageQueue splashQueue;
   DriverContext drvCtx;
   module_t *mod;               // multiboot module structure

   /* for the time being, I'll keep this here */
   //mb_main(magic, addr);

   // soon enough, all the architecture dependant stuff will be in the
   // archetectureInit() function... there's x86 stuff all over the place right now!!!
   if(architectureInit(magic, addr) != ErrorNoError)
   {
      // what to do here?  No console IO yet... need a method of telling user of an error that
      // doesn't rely on initialization...
   }

   driverManagerInit();

   // NOTE: these are hardcoded, and should be changed!!!
   rZeroFunction = (void (*)(void *))rZeroImports[4].symbolLocation;
   rZeroSetProgress = (void (*)(long))rZeroImports[3].symbolLocation;

   localMutexCreate(&testMutex, MutexTypeRecursive | MutexTypeFIFO);
   printf("Creating mutex %x\n", testMutex);
   localMutexLock(testMutex, TimeoutInfinite);

   // create the idle task
   taskCreate(&idleTask, NULL, "idle", idleEntry, NULL, TaskTypeOS, 4096, 255);  // lowest priority

   printf("Message queue is %x %x\n", splashQueueId, splashQueue);

   printf("init parsers\n");
   objectParsersInit();
   printf("init rdoff2\n");
   rdoff2_driverInit();

   objectKernelInit();

   temp = splashScreen;

   /* loop through all the modules, and parse/link them
    * into the kernel
    */
   mod = (module_t *) multibootInfo->mods_addr;
   for(i = 0; i < multibootInfo->mods_count; i++)
   {
      Object obj;
      Driver drv;

      //obj.mem = (char *)mod[i].mod_start;
      //obj.end = (char *)mod[i].mod_end;
      //obj.name = (char *)mod[i].string;
      printf("Inspecting boot module %s\n", mod[i].string);
      ec =
         objectCreate(&obj, (char *)mod[i].string, (void *)mod[i].mod_start,
                      mod[i].mod_end - mod[i].mod_start);
      if(ec == ErrorNoError)
      {
         objectLink(objectKernel, obj);
         objectDump(obj);

         /* perhaps this is a driver object? */
         ec = driverCreateFromObject(&drv, obj);
         if(ec == ErrorNoError)
         {
            /* cool, we've got a driver, add it to the manager */
            printf("___got a driver\n");
            driverManagerAdd(drv);
            
            
            printf("DriverManager tree is:\n");
            driverManagerShowTree();
         
            driverContextCreate(&drvCtx, "io.serial(0)");
            /** TODO: fix ddfc... trace should *not* be a part of communication! */
            driverContextExecute(drvCtx, "trace.enable(1)");
            driverContextExecute(drvCtx, "communication.trace.enable(1)");
            //driverContextExecute(drvCtx, "get()");
         
            driverContextExecute(drvCtx, "put(65)");
            driverContextExecute(drvCtx, "put(66)");
            driverContextExecute(drvCtx, "put(67)");
         }
         else
         {
            printf("___no driver\n");
         }
         //printf("___mod %d %d\n", mod[i].mod_start, mod[i].mod_end);
      }
   }

   printf("Usable memory: [Lower: %dkb, Upper %dkb]\n", multibootInfo->mem_lower,
          multibootInfo->mem_upper);
   
   keyHandlerInit();
   printf("setting handleKey to 0x%8x\n", temporaryKeyHandler);
   handleKey = temporaryKeyHandler;
   printf("handleKey is 0x%8x\n", handleKey);
          
   //*
   printf("splash screen is %x\n", splashScreen);
   printf("orig splash screen is -> %x\n", temp);

   // create a limited message queue, for now
   messageQueueCreate(&splashQueueId, 100);
   messageQueueMap( splashQueueId, &splashQueue );

   printf("++++ creating splash screen task!\n");
   taskCreate(&splashTask,
              NULL,
              "splashscreen",
              splashScreen,
              (void*)splashQueueId, //0x11223344,
              TaskTypeOS,
              4096, // stack size
              128); // priority
   // try to call directly...
   //splashScreen( splashQueueId );

   // fake initialization
   for(i = 0; i <= 100; i+=10)
   { 
      timerDelay(1000);
      printf("Sending message to queue of %d\n", i);
      messageQueueSend(&splashQueue, (Pointer)i);
   }
   //*/

   if(testsInit() == ErrorNotAvailable)
   {
      printf("Testing N/A\n");
   }
   else printf("Testing available\n");
   testsStart();
   
   for(i = 0; i < 10; i++)
   {
      printf("___testing %d \n", i);
   }
   
   //pagerDumpStats();

   while(1)
   {
      printf("main task is finished\n");
      printf("hlt loop\n");
      asm("stop: \n hlt \n jmp stop\n");
   }
   return;
}

void idleEntry(void *arg)
{
   uint32 i = 0;

   while(1)
   {
      // tight inner loops aren't good for idle threads... this
      // should really do something... that's a TODO! :)
      i++;
      if((i % 10000) == 0)      /*i/=2;// */
         printf("idle %d\n", i);
      asm("hlt");
   }
}

/* multitasking test!!! */
void jobOne(void)
{
   // Should NOT execute, because of IOPL!
   //asm("cli");
   //printf("Task Gate Link: 0x%x, EFlags: 0x%x", tss[3].link, tss[3].eflags);
   //if(tss[3].eflags & 16384)
   //  printf("NT\n");
   //else printf("\n");

   printf("Task one\n");
   //asm("int $128\n");
 loopOne:
   //VIDINC (*videoOne)++;
   // for overflow flag... just a test
   /*
      asm("movl $0xffffffff, %%eax\n"
      "addl $0x1, %%eax\n"
      :
      :
      : "eax");
    */
   goto loopOne;
}

void jobTwo(void)
{
   //printf("Task Gate Link: 0x%x, EFlags: 0x%x", tss[3].link, tss[3].eflags);
   /*
      asm(
      //"pushl %0\n"
      "pushl %1\n"
      "pushl %0\n"
      "call printf\n"
      "addl $8, %%esp\n"
      :
      : "g" (regPrint), "g" (tss[3].eflags)
      );
      if(tss[3].eflags & 16384)
      printf("NT\n");
      else printf("\n");

    */
   //printf("task 1 eflags: 0x%x .\n", tss[1].eflags);
 loopTwo:
   // VIDINC (*videoTwo)++;
   //asm("int $128\n");
   goto loopTwo;
}

/*
asm(
  ".global temp\n"
  "temp:\n"
  "jmp temp\n"
  */
  /*
     "push %eax\n"
     "push %ds\n"
     "pusha\n"
     "mov $0x08, %ax\n"
     "mov %ax, %ds\n"
     "call jobGateTask\n"
     "popa\n"
     "pop %ds\n"
     "pop %ax\n"
   */
  /*
     "iretl\n"
     // following line needed because it's a task gate!!!
     "jmp temp\n");
   */

/* This is a task gate... somewhere here this gate must be
 * added to the list of on-going tasks...
 */
 /*
    void jobGateTask(void) {
    //int i;
    //for(i = 0; i < 1000; i++)
    //printf("->Task Gate Link: 0x%x, EFlags: 0x%x\n", tss[3].link, tss[3].eflags);

    asm(
    //"pushl %0\n"
    "pushf\n"
    "pushl %0\n"
    "call printf\n"
    "addl $8, %%esp\n"
    :
    : "g" (regPrint)
    );
    loopThree:
    (*videoThree)++;
    goto loopThree;
    } */

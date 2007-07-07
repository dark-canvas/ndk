/* ndk - [ pager.c ]
 *
 * Contains code to initialize the pager, and
 * to convert to and from linear and physical
 * address spaces.
 *
 * Please see:
 *   /src/memory.c
 *
 * (c)2002 dcipher / neuraldk
 *           www.neuraldk.org
 */
#include "pager.h"

#include <stack.h>
#include <multiboot.h>
#include <propDb.h>
#include <klibc/assert.h>

// see ndk/docs/memoryStacks.kwd for more details
typedef struct
{
   uint32 total;
   Stack avail;
   Stack used;
} PageStack;

PageDirectory *sysPageDir;
PageStack pageStack;
uint32 totalMemory, totalPages;

PagerHeap pagerHeapKernel, pagerHeapApps, pagerHeapShared;
struct _PagerHeap pagerHeapKernelData = { (Pointer)0xC0000000, 1024*1024*1, PagerHeapExpandUp };   // 1gb
struct _PagerHeap pagerHeapAppsData   = { (Pointer)0x00000000, 1024*1024*3, PagerHeapExpandUp };   // 3gb
struct _PagerHeap pagerHeapSharedData = { (Pointer)0xC0000000, 1024*1024*3, PagerHeapExpandDown }; // 3gb down

// private functions...
static ErrorCode _pagerAllocPages( PagerHeap heap, uint32 numPages, Pointer base );
static ErrorCode _pagerFindContiguousPages( PagerHeap heap, uint32 numPages, Pointer *base );


// fix up these private functions...
void pagerCreatePageStack(void);
Boolean pagerTableExists(unsigned long tableNum);
void pagerCreateTable(unsigned long tableNum);
long pagerMapPage(unsigned long physAddr);   // TODO: remove, merge into new API
void *pagerLinToPhys(void *linearAddr);   // TODO: remove, merge into new API

/* these two are defined in start.asm... perhaps not the most perfect spot
 * to put them logically, but it makes sense for them to be here for
 * space conservation purposes (4kb alignment, etc)
 */
extern uint32 pageDirectoryBase;
extern uint32 pageTableBase;
extern uint32 pageTableConventionalMemBase;

ErrorCode pagerInit(void)
{
   PageTable *pTable;
   //PageTable *pTable1mb;
   Pointer kbase, mbase;
   uint32 ksize, msize;
   uint32 i, addr;
   uint32 pagesToAllocate;
   PhysicalAddress dummyPage;
   uint32 temp;

   printf("pager init\n");
   
   //pagerHeapKernelData.base = (Pointer)0xC0000000;
   //pagerHeapKernelData.numPages = 1024*1024;
   pagerHeapKernel = &pagerHeapKernelData;
   pagerHeapApps = &pagerHeapAppsData;
   pagerHeapShared = &pagerHeapSharedData;

   // find 4kb aligned address of page directory
   sysPageDir = (PageDirectory *)&pageDirectoryBase;

   /**
    * most of the pager initialization has been done inside start.asm
    * where the page directory, and page tables are setup to map the kernel
    * into the virtual address space at kernel_base_linear
    */

   /** 
    * @todo: unmap the memory between 1MB and 4MB (ie, the physical 
    * allocation of the kernel... it should always be accessed at the 
    * new virtual location!
    */

   printf("CR0: 0x%x\n", getCR0());
   printf("CR3: 0x%x\n", getCR3());

   pagerCreatePageStack();

   memoryGetKernelBase(&kbase);
   memoryGetKernelSize(&ksize);
   memoryGetModulesBase(&mbase);
   memoryGetModulesSize(&msize);
   printf("kernel base %x size %d\n", (long)kbase, (long)ksize);
   printf("modules base %x size %d\n", (long)mbase, (long)msize);

   return ErrorNoError;
}

ErrorCode pagerGetPageSize(uint32 *page)
{
   *page = 4096;
   return ErrorNoError;
}

ErrorCode pagerGetNewPhysical(PhysicalAddress * addr)
{
   if(pageStack.avail.pointer == 0)
   {
      printf("Not enough physical memory!\n");
      return ErrorOutOfMemory;
   }

   // place the physical address onto the used stack, and
   // return it
   *addr = (PhysicalAddress) stackPop(&pageStack.avail);
   stackPush(&pageStack.used, (long)*addr);

   return ErrorNoError;
}

// allocates a page anywhere in linear space... useful?  I dunno...
// I have doubts that this really works, and whether it should even be
// implemented... it's basically a really crude malloc...
/*
ErrorCode pagerGetNewLinear(LinearAddress * addr)
{
   PhysicalAddress pAddr;

   printf("pagerGetNewLinear()\n");

   // TODO: cleanup!  pagerMapPage is an old API as well..
   if(pagerGetNewPhysical(&pAddr) == ErrorNoError)
   {
      printf("Got physical %x\n", pAddr);
      *addr = (LinearAddress) pagerMapPage((uint32)pAddr);
      printf("Got linear %x\n", *addr);
      return ErrorNoError;
   }
   else
      return ErrorNotAvailable;
}
*/

// TODO: error check if page exists!
ErrorCode pagerMapPhysicalToLinear(PhysicalAddress physicalAddr, LinearAddress linearAddr)
{
   uint32 *pageMap = (uint32 *)0xffc00000;
   uint32 allocPageOffset = ((uint32)linearAddr / 4096);
   uint32 pointer;

   printf("pagerMapPhysicalToLinear %x -> %x\n", (long)physicalAddr, (long)linearAddr);
   pointer = allocPageOffset;

   // make sure to create a page table if it doesn't exist!!!
   if(pointer % 1024 == 0 && pagerTableExists(pointer / 1024) == False)
   {
      printf("pagerMapPhysicalToLinear -> create new table\n");
      pagerCreateTable(pointer / 1024);
   }

   // put physical page into linear space
   printf("pageMap %x tableNum %d, index %d, value 0x%8x\n", pageMap, pointer / 1024, pointer, physicalAddr);
   pageMap[pointer] = (long)physicalAddr | PAGE_PRESENT | PAGE_READ_WRITE | PAGE_P3_ACCESS;
   //physAddr = (PhysicalAddress)(pointer*4096);
   return ErrorNoError;
}

ErrorCode pagerUnmap(LinearAddress lin)
{
   ErrorCode err = ErrorNoError;
   uint32 *pages = (uint32 *)0xffc00000;
   uint32 index;

   index = (uint32)lin / 4096;
   
   if( pages[ index ] != 0 )
   {
      pages[ index ] = 0;
      invalidatePage( index * 4096 );
   }
}

ErrorCode pagerUnmapRange( LinearAddress lin, uint32 numPages)
{
   while( numPages-- )
   {
      pagerUnmap( lin );
      lin = (LinearAddress)( (uint32)lin + 4096 );
   }
}


ErrorCode pagerGetPhysical(LinearAddress lin, PhysicalAddress * addr)
{
   // TODO: clean this up... pagerLinToPhys is an old API!!!
   *addr = pagerLinToPhys((void *)lin);
}

ErrorCode pagerGetLinear(PhysicalAddress phys, LinearAddress * addr)
{
   // TODO: implement?
   return ErrorNotImplemented;
}

/**
 * Allocate a contiguous block of pages
 */
ErrorCode pagerAllocate( PagerHeap heap, uint32 numPages, Pointer *base )
{
   ErrorCode err = ErrorNoError;
   
   if( _pagerFindContiguousPages( heap, numPages, base ) == ErrorNoError )
   {
      err = _pagerAllocPages( heap, numPages, *base );
   }
   else
   {
      err = ErrorOutOfMemory;
   }
}

ErrorCode pagerMap( PagerHeap heap, PhysicalAddress phys, Pointer *base )
{
   ErrorCode ec = ErrorOutOfMemory;
   
   if( _pagerFindContiguousPages( heap, 1, &base ) == ErrorNoError )
   {
      ec = pagerMapPhysicalToLinear( phys, (LinearAddress)*base );
   }
   
   return ec;
}

ErrorCode pagerMapRange( PagerHeap heap, uint32 numPages, PhysicalAddress phys[], Pointer *base )
{
   ErrorCode ec = ErrorOutOfMemory;
   uint32 currentPos;
   uint32 i;
   
   if( _pagerFindContiguousPages( heap, numPages, base ) == ErrorNoError )
   {
      currentPos = *base;
      for( i = 0; i < numPages; i++ )
      {
         ec = pagerMapPhysicalToLinear( phys[i], (LinearAddress)currentPos );
         currentPos += 4096;
         
         /* what to do if this fails? */
         assert( ec == ErrorNoError );
      }
   }
   
   return ec;
}

/** heap required here? I believe so... _pagerFindContiguousPages will return base at top of an 
 *  expand down heap, so _pagerAllocPages must allocate the correct way
 */
static ErrorCode _pagerAllocPages( PagerHeap heap, uint32 numPages, Pointer base )
{
   ErrorCode err = ErrorNoError;
   PhysicalAddress page;
   LinearAddress linearPage = base;
   int32 inc = (heap->direction == PagerHeapExpandUp) ? 4096 : -4096;
   
   while( (err == ErrorNoError) && (numPages--) )
   {
      if( pagerGetNewPhysical( &page ) == ErrorNoError )
      {
         err = pagerMapPhysicalToLinear( page, linearPage );
         linearPage += inc;
      }
   }
   
   return err;
}

/** @TODO: test lines JW: - added to support expand down heaps */
static ErrorCode _pagerFindContiguousPages( PagerHeap heap, uint32 numPages, Pointer *base )
{
   ErrorCode err = ErrorNoError;
   uint32 *const InvalidBase = (uint32*)1;  /* since we're allocating pages, 
                                                a pointer of 1 isn't possible */
   uint32 *pages = (uint32 *)0xffc00000;
   uint32 *pgDir = (uint32 *)0xfffff000;
   uint32 heapBase = (uint32)(heap->base);
   uint32 currentPageTable;
   uint32 currentIndex;
   uint32 nextPageTableIndex;
   uint32 lastIndex;
   uint32 *nextPageTableBase;
   uint32 *currentAddr;
   uint32 contiguousPages;
   uint32 *contiguousBase = InvalidBase;
   int32 inc, dirInc;
   
   /* page dir exists... */
   currentPageTable = heapBase / (4096 * 1024);
   /* prime the pump by setting nextPageTableIndex to the current pageTableIndex */
   nextPageTableIndex = currentPageTable * 1024; 
   currentIndex = heapBase / 4096;
   contiguousPages = 0;
   
   /** @TODO properly handle expand down stacks */
   if( heap->direction == PagerHeapExpandUp )
   {
      inc = 1;
      dirInc = 1024;
      lastIndex = currentIndex + heap->numPages;
      nextPageTableBase = (uint32*)( (currentPageTable + 1) * (4096 * 1024) );
   }
   else
   {
      inc = -1;
      dirInc = -1024;
      lastIndex = currentIndex - heap->numPages;
      nextPageTableBase = (uint32*)( (currentPageTable - 1) * (4096 * 1024) );
   }
   
   
   printf("_pagerFindContiguousPages %d\n", numPages);

   while( (contiguousPages < numPages) && (currentIndex < lastIndex) )
   {
      /* if we've hit a new page table, check that it exists before indexing into it */
      if( currentIndex == nextPageTableIndex )
      {
         // JW: nextPageTableIndex += 1024;
         nextPageTableIndex += dirInc;
         /* 
          * if the page table doesn't exit, it means we could map it in 
          * for 1024 contiguous pages
          */
         if( pgDir[ currentPageTable ] == 0 )
         {
            if( contiguousBase == InvalidBase )
            {
               contiguousBase = (uint32*)(currentIndex * 4096);
            }
            // JW: contiguousPages += 1024;
            // JW: currentIndex += 1024;
            // JW: currentPageTable++;
            contiguousPages += dirInc;
            currentIndex += dirInc;
            currentPageTable += inc;
            continue;
         }

         //JW: currentPageTable++;
         currentPageTable += inc;
      }
      
      /* if this page exists, we've lost contigous blocks */
      if( pages[ currentIndex ] )
      {
         contiguousBase = InvalidBase;
         contiguousPages = 0;
      }
      else
      {
         //JW: contiguousPages++;
         contiguousPages += inc;
         if( contiguousBase == InvalidBase )
         {
            contiguousBase = (uint32*)(currentIndex * 4096);
         }
      }
   
      // JW: currentIndex++;
      currentIndex += inc;
   }
   
   if( contiguousBase != InvalidBase )
   {
      *base = (Pointer)contiguousBase;
      err = ErrorNoError;
   }
   else
   {
      err = ErrorNotFound;
   }
   
   printf("_pagerFindContiguousPages err=0x%x\n", err);
   
   return err;
}

ErrorCode pagerFree( PagerHeap heap, uint32 numPages, Pointer base )
{
   ErrorCode err = ErrorNoError;
   uint32 *pages = (uint32 *)0xffc00000;
   uint32 allocBase = (uint32)base;
   uint32 currentIndex;
   uint32 phys;

   currentIndex = allocBase / 4096;
   
   /* for now, assume all pages truely are mapped (an exception will be thrown otherwise) */
   while( numPages-- )
   {
      if( pages[ currentIndex ] != 0 )
      {
         phys = ( pages[ currentIndex ] & 0xfffff000 );
         pages[ currentIndex ] = 0;
         invalidatePage( currentIndex * 4096 );
         
         /* be sure to put page back on the stack */
         // place the physical address onto the used stack, and
         // return it
         /**
          * @TODO @NOTE: for now, we just pop any page off the used stack... this means
          * the used stack will not be accurate.  We place the correct page on the available 
          * stack, however (do we even need to track the used pages?)
          */
         stackPop(&pageStack.used);
         stackPush(&pageStack.avail, (long)phys );         
      }
      else
      {
         err = ErrorNotFound;
      } 
      currentIndex++;
   }
   
   return err;
}

/**
 * This will create a fresh new page directory with nothing actually
 * mapped into it except the kernel, at 3GB
 */
ErrorCode pagerCreateNew(PhysicalAddress *addr)
{
   // allocate a physical page, map it somewhere
   // copy current page directory into this page
   // return the page
}

// PRIVATE...

void pagerCreatePageStack(void)
{
   module_t *mod;
   uint32 tokPhys, tokLin;
   uint32 i;
   uint32 lastPageOfStack;

   /** multiboot should be in the first 1mb... which is identity mapped */
   printf("multiboot info %x\n", multibootInfo);
   assert( (uint32)multibootInfo < (uint32)(1024*1024) );

   printf("Usable memory: [Lower: %dkb, Upper %dkb]\n", multibootInfo->mem_lower,
          multibootInfo->mem_upper);

   // don't use mem_lower to calculate total memory... it'll return
   // 640k (ie, it doesn't include the bios).  Use 1024k (ie, 1MB)
   totalMemory = (multibootInfo->mem_upper + 1024) * 1024;
   totalPages = totalMemory / PAGE_SIZE;

   // kernel is currently always fixed @ 1MB mark, but could be any length
   // Use bssEnd to calculate total space used by kernel, remember to round
   // kernelEnd _UP_ to the nearest page.
   // TODO: UNUSED: move to memory.c
   //kernelStart = (1024 * 1024) / PAGE_SIZE;
   //kernelEnd = ((long)&bssEnd + PAGE_SIZE - ((long)&bssEnd & (PAGE_SIZE-1))) / PAGE_SIZE;

   // get the end address of the last module (since its from GRUB, it'll be physical)
   mod = (module_t *) ( multibootInfo->mods_addr);
   tokPhys = (long)mod[multibootInfo->mods_count - 1].mod_end;

   // make sure it's at least dword aligned (rounding up!)
   tokPhys += 4 - (tokPhys & 3);
   tokLin = tokPhys - propertyGetAsInteger(kernel_base_physical) 
                    + propertyGetAsInteger(kernel_base_linear);
   printf("top of kernel, physical: 0x%8x, linear: 0x%8x\n", tokPhys, tokLin);

   /* The following calculations gave me much grief when
    * initially developing this code.  I had replaced addr
    * with dmaStack.base, or appStack.base when calculating
    * the used base pointer... although the two are exactly
    * equivalent (printf confirms), the calculation came
    * out wrong!  Just a word of warning...
    */
   /** TODO: since the alloc base is at 3gb now, there will be issues when available memory 
    * is > 1GB (overflow).  The kernel needs to be capped off at 1GB memory usage
    */
   printf("Creating page stack at: 0x%8x\n", tokLin);
   pageStack.total = totalPages;
   pageStack.avail.flags = STACK_EXPAND_DOWN;
   pageStack.avail.pointer = 0; //dmaStack.total - 1;
   pageStack.avail.base = tokLin;
   pageStack.used.flags = STACK_EXPAND_UP;
   pageStack.used.base = (tokLin + 4 * totalPages);
   pageStack.used.pointer = 0;

   printf("pageStack.total = %d\n", pageStack.total );

   /* Add all memory to the page stack except the first MB (conventional
    * memory -> to be maintained by ndk itself) and the memory that's
    * already allocated by the kernel and the page stack
    */
   //lastPageOfStack = (pageStack.used.base / 4096) + 2;   // TODO: NOTE: off by one?
   lastPageOfStack = (tokPhys / 4096) + 2;   // TODO: NOTE: off by one?
   printf("lastPageOfStack %x pageStack.total %d\n", lastPageOfStack, pageStack.total);
   for(i = pageStack.total; i > lastPageOfStack; i--)
   {
      //if(!pagerPageUsedByKernel(i))
      stackPush(&pageStack.avail, i * PAGE_SIZE);
      //printf("pushing page %x onto stack\n", i * PAGE_SIZE);
   }
}

Boolean pagerTableExists(unsigned long tableNum)
{
   uint32 *pgDir = (uint32 *)0xfffff000;

   return pgDir[(uint32)tableNum] == 0 ? False : True;
}

void pagerCreateTable(unsigned long tableNum)
{
   uint32 *pageDirectory = (uint32 *)0xfffff000;
   uint32 *pages = (uint32 *)0xffc00000;
   uint32 *pageTable;
   uint32 i;

   printf("pager: creating new table #%d\n", tableNum);
   // get a page from the kernel
   //pageTable = (long *)memoryAllocUnmappedPage();
   pagerGetNewPhysical((PhysicalAddress *) & pageTable);
   printf("received page 0x%8x\n", pageTable);

   printf("Adding to directory\n");
   // and assign it to our page directory (must do before we write to it)
   pageDirectory[tableNum] = (long)pageTable | PAGE_PRESENT | PAGE_READ_WRITE | PAGE_P3_ACCESS;;

   // zero it out
   printf("And clearing\n");
   for(i = 0; i < 1024; i++)
      pages[tableNum * 1024 + i] = 0;  //pageTable[i] = 0;
}

long pagerMapPage(unsigned long physAddr)
{
   uint32 *pages = (uint32 *)0xffc00000;
   uint32 allocPageOffset = (4 * 1024 * 1024) / 4096;
   uint32 pointer;

   // simple way to find available slot
   pointer = allocPageOffset;
   while(pages[pointer++] != 0);

   // put physical page into linear space
   pages[pointer] = physAddr | PAGE_PRESENT | PAGE_READ_WRITE | PAGE_P3_ACCESS;
   return pointer * 4096;       //1024;
}

void *pagerLinToPhys(void *linearAddr)
{
   uint32 *pages = (uint32 *)0xffc00000;
   uint32 linAddr = (uint32)linearAddr;
   uint32 physAddr;
   uint32 bottom4k;
   uint32 pageTableNum;
   uint32 pageIndex;

   // save the bottom 4k, and remove it from the linear address
   bottom4k = linAddr & 4095;
   linAddr -= bottom4k;

   // debugging info...
   printf("page aligned linAddr: 0x%8x\n", linAddr);

   // calculate which page table to look into
   pageTableNum = (unsigned long)linAddr / (4096 * 1024);
   //printf("table %d, index %d\n", pageTableNum, pageTableIndex);
   // Check if this page table exists!
   if(!pagerTableExists(pageTableNum))
   {
      printf("Page table doesn't exist for linear address 0x%8x\n", linAddr);
      return 0;
   }

   // calculate the offset into the page tables, and get our physical address
   pageIndex = (unsigned long)linAddr >> 12;
   physAddr = pages[(unsigned long)pageIndex] & 0xfffff000;

   // add the bottom 4k
   physAddr += bottom4k;

   return (void *)physAddr;
}

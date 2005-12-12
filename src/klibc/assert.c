#include "assert.h"

void _assert(uint32 cond, char *fname, uint32 location)
{
   uint32 x = 0;
   uint32 y = 0;

   if(!cond)
   {
      printf("ASSERT: %s:%d\n", fname, location);
      x /= y;
   }
}

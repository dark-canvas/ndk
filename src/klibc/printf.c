/* ndk - [ printf.c ]
 *
 * Contains code for the libc printf function
 *
 * (c)2002 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include <printf.h>
#include <console.h>

/* Format a string and print it on the screen, just like the libc
   function printf. */
void printf(const char *format, ...)
{
   char **arg = (char **)&format;
   int c;
   char buf[20];
   int length;

   arg++;

   while((c = *format++) != 0)
   {
      length = 0;
      if(c != '%')
         consolePutChar(c);
      else
      {
         char *p;

         c = *format++;
         while(c >= '0' && c <= '9')
         {
            length *= 10;
            length += c - '0';
            c = *format++;
         }
         switch (c)
         {
         case 'd':
         case 'i':
         case 'u':
         case 'x':
            itoa(buf, c, *((int *)arg++), length);
            p = buf;
            goto string;
            break;

         case 's':
            p = *arg++;
            if(!p)
               p = "(null)";

          string:
            while(*p)
               consolePutChar(*p++);
            break;

         default:
            consolePutChar(*((int *)arg++));
            break;
         }
      }
   }
}

/* Convert the integer D to a string and save the string in BUF. If
   BASE is equal to 'd', interpret that D is decimal, and if BASE is
   equal to 'x', interpret that D is hexadecimal. */
void itoa(char *buf, int base, int d, signed int length)
{
   char *p = buf;
   char *p1, *p2;
   unsigned long ud = d;
   int divisor = 10;

   /* If %d is specified and D is minus, put `-' in the head. */
   if(base == 'd' && d < 0)
   {
      *p++ = '-';
      buf++;
      ud = -d;
   }
   else if(base == 'x')
      divisor = 16;

   /* Divide UD by DIVISOR until UD == 0. */
   do
   {
      int remainder = ud % divisor;

      *p++ = (remainder < 10) ? remainder + '0' : remainder + 'a' - 10;
      length--;
   }
   while(ud /= divisor);

   while(length > 0)
   {
      *p++ = '0';
      length--;
   }

   /* Terminate BUF. */
   *p = 0;

   /* Reverse BUF. */
   p1 = buf;
   p2 = p - 1;
   while(p1 < p2)
   {
      char tmp = *p1;

      *p1 = *p2;
      *p2 = tmp;
      p1++;
      p2--;
   }
}

void putchar(int c)
{
   consolePutChar(c);
}

/* ndk - [ debug.c ]
 *
 * Code I use occasionally to debug the
 * ndk kernel.  Makes life a little
 * easier ;)
 *
 * (c)2002 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "debug.h"

void debugEnter(char *func, char *pattern, ...) {
#ifdef DEBUG_ENTER_LEAVE
  char **arg = (char **) &pattern;

  arg++;

  consoleOut("+ %s: [", func);
  consoleOut(pattern, arg);
  consoleOut("]\n");
#endif
  return;
}

void debugLeave(char *func, char *pattern, ...) {
#ifdef DEBUG_ENTER_LEAVE
  char **arg = (char **) &pattern;

  arg++;

  consoleOut("- %s: [", func);

  if(pattern)
    consoleOut(pattern, arg);
  else
    consoleOut("void");

  consoleOut("]\n");
#endif
  return;
}

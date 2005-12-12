/* ndk - [ testsMutex.c ]
 *
 * Code to test the ndk mutex implementation
 *
 * (c)2005 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "tests.h"
#include <console.h>

static ErrorCode testsMutexOne(TestCase me);

ErrorCode testsMutexInit(TestGroup * group)
{
   TestCase tc;

   testGroupCreate(group, "mutex");

   testCaseCreate(&tc, "mutex 1", testsMutexOne);
   testGroupAddTestCase(*group, tc);
}

static ErrorCode testsMutexOne(TestCase me)
{
   printf("in test case one!\n");
}

/* ndk - [ console.h ]
 *
 * Basic console IO for kernel
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

/**
 * @defgroup Console console.h: Basic console IO
 * @ingroup core
 *
 * This file defines a interface for working with multiple consoles
 */
/** @{ */

#ifndef __ndk_console_h__
#define __ndk_console_h__

#include <errorCodes.h>

ErrorCode consoleClear(void);

/* pointer to valid printf function TODO: hide the pointer!*/
extern void (*consoleOut)(const char *format, ...);

static void itoa (char *buf, int base, int d, signed int length);
static void putchar (int c);
void printf (const char *format, ...);

#endif

/** @} */

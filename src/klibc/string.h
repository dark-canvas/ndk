/* ndk - [ string.h ]
 *
 * libc string functions used by kernel
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

#ifndef __ndk_string_h__
#define __ndk_string_h__

int strncmp(char *s1, char *s2, long n);
int strcmp(char *s1, char *s2);

void *memcpy(void *dst0, void *src0, long size);
void *memset(void *dst, int c, int n);

#endif

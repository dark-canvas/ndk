/* ndk - [ gdt.c ]
 *
 * Contains an "array" object, which encompases
 * the GDT.
 *
 * Please see:
 *   /src/array.c
 *
 * (c)2002 dcipher / neuraldk
 *           www.neuraldk.org
 */

#include "gdt.h"

/* IDT @ 0x800, 256 entries, 8 bytes long */
Array GDT = { 0x00000800, 256, 8 };

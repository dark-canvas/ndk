# NDK Operating System Makefile
# (c) 2002 neuraldk:
#          carbonBased,
#          dcipher

AS=     nasm
CC=     gcc
AFLAGS= -f elf
CFLAGS= -WALL -Xlinker -T -Xlinker ldscript -ffreestanding -fno-builtin -nostdlib -nostartfiles -s
CSRCS=  array.c     \
	console.c   \
	debug.c     \
	descgate.c  \
	gdt.c       \
	idt.c       \
	io.c        \
	memory.c    \
	multiboot.c \
	ndk.c       \
	pager.c     \
	pic.c       \
	rZero.c     \
	stack.c     \
	string.c    \
	task.c      \
	timer.c     \
	vm86.c
COBJS=  $(CSRCS:.c=.o)
CHDRS=  $(COBJS:.c=.h)
ASRCS=  isr.asm     \
	pmode.asm   \
	vm86asm.asm
AOBJS=  $(ASRCS:.asm=.o)
AHDRS=  $(AOBJS:.asm=.h)
OUTPUT= test

.SUFFIXES: .c .o .h .asm

all: $(SRCS) $(OUTPUT)

$(OUTPUT): start.o $(COBJS) $(AOBJS)
	$(CC) $(CFLAGS) start.o $(COBJS) $(AOBJS) -o $(OUTPUT)

start.o: start.asm
	$(AS) $(AFLAGS) start.asm

.c.o: $(CHDRS) $(AHDRS)
	$(CC) -c -fno-builtin $<

.asm.o:
	$(AS) $(AFLAGS) $<

dep:
	makedepend *.c

clean:
	rm $(OUTPUT)
	rm -f $(COBJS) $(AOBJS)


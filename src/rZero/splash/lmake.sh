#!/bin/bash
#
# dcipher, nerualdk

nasm -f rdf fixedasm.asm
lcc -o fixed.rdf -c fixed.c
lcc -o rZeroSplash.rdf -c rZeroSplash.c
#a2i fixed.s
#a2i rZeroSplash.s
#nasm -f rdf rZeroSplash.asm
#nasm -f rdf fixed.asm
#nasm -f rdf fixedasm.asm
ldrdf -o splash.rdf rZeroSplash.rdf fixed.rdf fixedasm.rdf


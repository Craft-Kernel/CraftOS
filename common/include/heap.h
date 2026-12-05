#pragma once
#include <stddef.h>
#include <stdint.h>

/*
 * memory for things too big to keep in a fixed place, like decoded pictures
 * and web pages. the kernel and craftos each call heap_init once at boot,
 * with the stretch of memory their heap gets to use. kmalloc hands back memory lined up on a 16 byte
 * boundary, or null if it's run out; kzalloc does the same and fills it with
 * zeros. kfree gives a block back, and krealloc makes one bigger, moving it
 * if it has to.
 */
void heap_init(uintptr_t start, uintptr_t end);
void *kmalloc(size_t size);
void *kzalloc(size_t size);
void kfree(void *p);
void *krealloc(void *p, size_t size);
size_t heap_used(void);
size_t heap_size(void);

#pragma once
#include <abi.h>
#include <stdint.h>

/*
 * making a system call: the number goes in eax, the arguments in ebx, ecx,
 * edx, esi and edi, and int 0x80 drops into the kernel. whatever the kernel
 * leaves in eax is the answer. this is the only way craftos can ask the
 * kernel for anything (see abi.h for the list).
 */
static inline uint32_t syscall5(uint32_t n, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    uint32_t ret;
    __asm__ volatile("int $0x80"
                     : "=a"(ret)
                     : "a"(n), "b"(a), "c"(b), "d"(c), "S"(d), "D"(e)
                     : "memory");
    return ret;
}

static inline uint32_t syscall0(uint32_t n) { return syscall5(n, 0, 0, 0, 0, 0); }
static inline uint32_t syscall1(uint32_t n, uint32_t a) { return syscall5(n, a, 0, 0, 0, 0); }
static inline uint32_t syscall2(uint32_t n, uint32_t a, uint32_t b) { return syscall5(n, a, b, 0, 0, 0); }
static inline uint32_t syscall3(uint32_t n, uint32_t a, uint32_t b, uint32_t c) { return syscall5(n, a, b, c, 0, 0); }

/* craftos can't go on. the kernel stops it and starts it again. */
void os_fail(const char *reason) __attribute__((noreturn));

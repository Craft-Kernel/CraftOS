# the very first craftos code that runs. the kernel has copied craftos into
# its memory and started this thread in ring 3, with the stack already
# pointing at the top of craftos's memory. all that's left is to line the
# stack up the way c code expects and call os_main. it never comes back. on
# the off chance it did, the thread tells the kernel it's finished, and the
# kernel starts craftos again.

.section .text
.global _start
.type _start, @function
_start:
    and  $-16, %esp
    call os_main
1:  mov  $0, %eax           # SYS_THREAD_EXIT
    int  $0x80
    jmp  1b
.size _start, . - _start

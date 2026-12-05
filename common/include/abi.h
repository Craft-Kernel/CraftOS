#pragma once
#include <stdbool.h>
#include <stdint.h>

/*
 * everything the craft kernel and craftos have to agree on. the kernel and the
 * os are two separate programs now: the kernel runs in ring 0 and owns the
 * hardware, and craftos runs on top of it in ring 3, where it can't touch a
 * port or a byte of kernel memory. the only way across is a system call
 * (int 0x80), so the numbers and the shapes of the things passed back and
 * forth live here, where both sides can see them.
 */

/* ---- memory ---- */

/*
 * craftos is linked to run at 32 mib, and everything from there up to the top
 * of ram belongs to it. below that is the kernel's: its code, its stacks, its
 * heap, and the copy of craftos it loads from.
 */
#define USER_BASE 0x02000000u

/* ---- the screen ---- */

#define GFX_WIDTH  1280
#define GFX_HEIGHT 720

#define FONT_W 8
#define FONT_H 16

/* ---- time ---- */

#define TIMER_HZ 100

/* ---- keys ---- */

/*
 * keys come through as ordinary characters, except for these, which borrow
 * control codes nobody can type.
 */
#define KEY_UP   0x11
#define KEY_DOWN 0x12
#define KEY_PGUP 0x13
#define KEY_PGDN 0x14
#define KEY_F11  0x15
#define KEY_CTRL_ALT_DEL 0x16
#define KEY_LEFT  0x17
#define KEY_RIGHT 0x18

/* ---- tasks ---- */

#define MAX_TASKS 24

enum task_state {
    TASK_FREE,
    TASK_READY,
    TASK_WAITING,
    TASK_SLEEPING,
    TASK_PAUSED,
    TASK_DEAD,
};

/*
 * a thread really runs. an app is just a name in the list for a window the
 * desktop is showing, so you can see it in ps and close it from there.
 */
enum task_kind { TASK_THREAD, TASK_APP };

/* errors are negative numbers, the same as the file system's. */
enum {
    TASK_ERR_NO_SUCH = -1,
    TASK_ERR_PROTECTED = -2,
    TASK_ERR_FULL = -3,
    TASK_ERR_NOT_THREAD = -4,
};

/*
 * the part of a task anyone's allowed to look at. the kernel's own task
 * record starts with exactly these fields, and the os gets a copy of them
 * when it asks for the task list. user says whether it runs in ring 3 (part
 * of craftos) or ring 0 (part of the kernel).
 */
#define TASK_PUBLIC_FIELDS \
    int pid;               \
    int state;             \
    int kind;              \
    bool user;             \
    char name[16];         \
    char info[48];         \
    uint32_t started;      \
    uint32_t ticks;        \
    uint32_t cpu_percent;

struct task_info {
    TASK_PUBLIC_FIELDS
};

/* ---- the mouse ---- */

struct mouse_state {
    int x, y;
    int wheel;
    uint8_t buttons;
    bool has_wheel;
};

/* ---- the network ---- */

struct net_config {
    bool card;          /* we found a card we know how to drive */
    bool configured;    /* we've got an ip address */
    uint8_t mac[6];
    uint32_t ip, mask, gateway, dns, dhcp_server;
    uint32_t lease_secs;
    uint32_t rx_frames, tx_frames, rx_bytes, tx_bytes;
};

enum {
    NET_ERR_NO_CARD = -1,
    NET_ERR_NO_ADDRESS = -2,
    NET_ERR_TIMEOUT = -3,
    NET_ERR_NO_HOST = -4,
    NET_ERR_REFUSED = -5,
    NET_ERR_RESET = -6,
    NET_ERR_FULL = -7,
    NET_ERR_CLOSED = -8,
    NET_ERR_BAD_URL = -9,
    NET_ERR_NO_ROUTE = -10,
};

/* ---- how much memory there is ---- */

struct mem_info {
    uint32_t total_kib;         /* everything above 1 mib, as the bootloader said */
    uint32_t user_start;        /* the os's own memory, from here... */
    uint32_t user_end;          /* ...up to here */
    uint32_t kernel_heap_used;
    uint32_t kernel_heap_size;
};

/* ---- the system calls ---- */

/*
 * the number goes in eax and up to five arguments in ebx, ecx, edx, esi and
 * edi. whatever the call gives back comes out in eax. pointers have to point
 * into the os's own memory, or the call fails.
 */
#define SYSCALL_VECTOR 0x80

enum {
    /* threads, and the task list */
    SYS_THREAD_EXIT,        /* () */
    SYS_THREAD_SPAWN,       /* (name, eip, esp) -> pid */
    SYS_YIELD,              /* () */
    SYS_WAIT,               /* () sleeps until the next interrupt */
    SYS_SLEEP,              /* (ticks) */
    SYS_PREEMPT,            /* (allow) -> whether it was allowed before */
    SYS_TASK_SELF,          /* () -> pid */
    SYS_TASK_LIST,          /* (struct task_info *out, max) -> how many */
    SYS_TASK_KILL,          /* (pid, anyway) */
    SYS_TASK_PAUSE,         /* (pid, pause) */
    SYS_TASK_RENAME,        /* (pid, name) */
    SYS_TASK_SET_INFO,      /* (info) for the calling thread */
    SYS_TASK_ADD_APP,       /* (name) -> pid */
    SYS_TASK_REMOVE,        /* (pid) */

    /* time */
    SYS_TICKS,              /* () -> timer ticks since boot */
    SYS_RTC,                /* (int out[6]) hour, minute, second, year, month, day */

    /* the keyboard and mouse */
    SYS_KEY,                /* (wait) -> a key, or 0 if there wasn't one */
    SYS_MOUSE,              /* (struct mouse_state *out, peek) */

    /* the text screen */
    SYS_CONSOLE_WRITE,      /* (buf, len) */
    SYS_CONSOLE_COLOR,      /* (fg, bg) */
    SYS_CONSOLE_CLEAR,      /* () */
    SYS_CONSOLE_LOG,        /* (buf, size) -> length of the boot log */
    SYS_SERIAL_WRITE,       /* (buf, len) just to the serial port, not the screen */

    /* graphics */
    SYS_SCREEN_GRAPHICS,    /* () -> address of the pixels, or 0 */
    SYS_SCREEN_TEXT,        /* () */
    SYS_SCREEN_FONT,        /* (uint8_t out[256 * FONT_H]) the vga font */

    /* the machine */
    SYS_POWER,              /* (POWER_OFF or POWER_RESTART) */
    SYS_MEM_INFO,           /* (struct mem_info *out) */
    SYS_RANDOM,             /* (uint32_t *out, words) */
    SYS_PCI_DESCRIBE,       /* (buf, size) -> length */

    /* the network */
    SYS_NET_INFO,           /* (struct net_config *out) */
    SYS_NET_DHCP,           /* () -> true once there's an address */
    SYS_NET_PING,           /* (ip, seq, timeout) -> round trip in ticks, or an error */
    SYS_NET_RESOLVE,        /* (name, uint32_t *ip) -> 0 or an error */
    SYS_NET_DESCRIBE,       /* (buf, size) -> length */
    SYS_TCP_CONNECT,        /* (ip, port, timeout) -> socket, or an error */
    SYS_TCP_WRITE,          /* (s, buf, len) */
    SYS_TCP_READ,           /* (s, buf, max) */
    SYS_TCP_CLOSE,          /* (s) */

    /* the sb16 sound card */
    SYS_SOUND_INFO,         /* () -> 1 if there's a card, 0 if not */
    SYS_SOUND_CHIME,        /* (CHIME_BOOT, CHIME_DESKTOP or CHIME_DIALOG) plays in the background */

    /* when craftos can't go on */
    SYS_OS_FAIL,            /* (reason) the kernel starts craftos again */

    SYS_COUNT,
};

enum { POWER_OFF, POWER_RESTART };

enum { CHIME_BOOT, CHIME_DESKTOP, CHIME_DIALOG };

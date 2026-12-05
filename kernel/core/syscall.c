#include <console.h>
#include <cpu.h>
#include <heap.h>
#include <io.h>
#include <net.h>
#include <os.h>
#include <pci.h>
#include <random.h>
#include <sb16.h>
#include <screen.h>
#include <string.h>
#include <task.h>

/*
 * system calls: the one door between craftos and the kernel. craftos puts a
 * number in eax and its arguments in ebx, ecx, edx, esi and edi, then raises
 * interrupt 0x80. that lands here, on the calling thread's own kernel stack,
 * and whatever we put back in eax is what the call gives back.
 *
 * the kernel never trusts a pointer it's handed. anything we're about to read
 * or write through gets checked first (user_range_ok), so craftos can only
 * ever point us at its own memory, never at the kernel's. a bad pointer just
 * fails the call with -1.
 */

#define BAD (-1)

/* copies a name out of craftos's memory, cut short to fit, or false if it's not all there. */
static bool user_name(const char *s, char *out, int size)
{
    if (!user_string_ok(s, 256))
        return false;
    strlcpy(out, s, size);
    return true;
}

/* the task list, cut down to the public part of each task. */
static int task_list(struct task_info *out, int max)
{
    if (max < 0 || !user_range_ok(out, max * sizeof(*out)))
        return BAD;
    struct task *list[MAX_TASKS];
    int n = task_snapshot(list, MAX_TASKS);
    if (n > max)
        n = max;
    for (int i = 0; i < n; i++)
        memcpy(&out[i], list[i], sizeof(*out));
    return n;
}

/*
 * craftos can stop, pause and rename its own tasks, but the kernel's are off
 * limits to it, however much it insists.
 */
static int own_task(int pid)
{
    struct task *t = task_by_pid(pid);
    if (!t || t->state == TASK_DEAD)
        return TASK_ERR_NO_SUCH;
    return t->user ? 0 : TASK_ERR_PROTECTED;
}

static int task_pause_call(int pid, bool pause)
{
    int err = own_task(pid);
    if (err)
        return err;
    return pause ? task_pause(pid) : task_resume(pid);
}

static int kill_call(int pid, bool anyway)
{
    int err = own_task(pid);
    if (err)
        return err;
    return anyway ? task_kill_anyway(pid) : task_kill(pid);
}

/*
 * craftos isn't allowed to switch interrupts off any more, which is how it
 * used to stop other threads cutting in on something delicate. this does the
 * same job for its own threads: while a thread has asked, the timer won't
 * swap it out. it gives back whether swapping was allowed before, so calls
 * can nest the way irq_save and irq_restore did.
 */
static int preempt_call(bool allow)
{
    struct task *t = task_current();
    bool was = t->no_preempt == 0;
    if (allow) {
        if (t->no_preempt > 0)
            t->no_preempt--;
    } else {
        t->no_preempt++;
    }
    return was;
}

static int key_call(bool wait)
{
    char c;
    if (wait)
        return (uint8_t)keyboard_getchar();
    return keyboard_poll(&c) ? (uint8_t)c : 0;
}

static int mouse_call(struct mouse_state *out, bool peek)
{
    if (!user_range_ok(out, sizeof(*out)))
        return BAD;
    uint8_t buttons;
    if (peek)
        mouse_peek(&out->x, &out->y, &buttons, &out->wheel);
    else
        mouse_get(&out->x, &out->y, &buttons, &out->wheel);
    out->buttons = buttons;
    out->has_wheel = mouse_has_wheel();
    return 0;
}

static int rtc_call(int *out)
{
    if (!user_range_ok(out, 6 * sizeof(int)))
        return BAD;
    rtc_time(&out[0], &out[1], &out[2]);
    rtc_date(&out[3], &out[4], &out[5]);
    return 0;
}

static int console_write_call(const char *buf, int len)
{
    if (len < 0 || !user_range_ok(buf, len))
        return BAD;
    for (int i = 0; i < len; i++)
        console_putc(buf[i]);
    return len;
}

static int serial_write_call(const char *buf, int len)
{
    if (len < 0 || !user_range_ok(buf, len))
        return BAD;
    serial_write(buf, len);
    return len;
}

static int console_log_call(char *buf, int size)
{
    if (size <= 0 || !user_range_ok(buf, size))
        return BAD;
    int len;
    const char *log = console_log(&len);
    if (len > size - 1)
        len = size - 1;
    memcpy(buf, log, len);
    buf[len] = '\0';
    return len;
}

static int font_call(uint8_t *out)
{
    if (!user_range_ok(out, 256 * FONT_H))
        return BAD;
    screen_font(out);
    return 0;
}

static int power_call(int how)
{
    if (how == POWER_RESTART)
        machine_reboot();
    machine_poweroff();
    return BAD;
}

static int mem_call(struct mem_info *out)
{
    if (!user_range_ok(out, sizeof(*out)))
        return BAD;
    out->total_kib = system_mem_kib();
    out->user_start = USER_BASE;
    out->user_end = paging_user_end();
    out->kernel_heap_used = heap_used();
    out->kernel_heap_size = heap_size();
    return 0;
}

static int random_call(uint32_t *out, int words)
{
    if (words < 0 || !user_range_ok(out, words * 4))
        return BAD;
    random_pool(out, words);
    return 0;
}

/* for the calls that fill in some text, like /proc/net and lspci. */
static int describe_call(int (*describe)(char *buf, int size), char *buf, int size)
{
    if (size <= 0 || !user_range_ok(buf, size))
        return BAD;
    return describe(buf, size);
}

static int net_info_call(struct net_config *out)
{
    if (!user_range_ok(out, sizeof(*out)))
        return BAD;
    *out = net;
    return 0;
}

static int resolve_call(const char *name, uint32_t *ip)
{
    char host[256];
    if (!user_name(name, host, sizeof(host)) || !user_range_ok(ip, sizeof(*ip)))
        return BAD;
    return net_resolve(host, ip);
}

/*
 * reading and writing a connection. tcp_write waits until the other side has
 * the data and tcp_read never waits, so both are fine to do straight from
 * craftos's buffers.
 */
static int tcp_write_call(int s, const void *buf, int len)
{
    if (len < 0 || !user_range_ok(buf, len))
        return BAD;
    return tcp_write(s, buf, len);
}

static int tcp_read_call(int s, void *buf, int max)
{
    if (max < 0 || !user_range_ok(buf, max))
        return BAD;
    return tcp_read(s, buf, max);
}

/* craftos gave up on its own. the thread that asked never comes back. */
static void os_fail_call(const char *reason)
{
    char why[64];
    if (!user_name(reason, why, sizeof(why)))
        strlcpy(why, "it gave up", sizeof(why));
    os_fault(why, 0, 0);
    task_exit();
}

static int spawn_call(const char *name, uint32_t eip, uint32_t esp)
{
    char n[16];
    if (!user_name(name, n, sizeof(n)) || !user_range_ok((void *)eip, 1) || !user_range_ok((void *)(esp - 16), 16))
        return BAD;
    return task_spawn_user(n, eip, esp);
}

static int rename_call(int pid, const char *name)
{
    char n[16];
    if (!user_name(name, n, sizeof(n)))
        return BAD;
    int err = own_task(pid);
    if (err)
        return err;
    task_rename(pid, n);
    return 0;
}

static int set_info_call(const char *info)
{
    struct task *t = task_current();
    return user_name(info, t->info, sizeof(t->info)) ? 0 : BAD;
}

static int add_app_call(const char *name)
{
    char n[16];
    return user_name(name, n, sizeof(n)) ? task_add_app(n) : BAD;
}

void syscall_handler(struct regs *r)
{
    uint32_t a = r->ebx, b = r->ecx, c = r->edx;
    int ret = BAD;

    switch (r->eax) {
    case SYS_THREAD_EXIT:     task_exit();
    case SYS_THREAD_SPAWN:    ret = spawn_call((const char *)a, b, c); break;
    case SYS_YIELD:           task_yield(); ret = 0; break;
    case SYS_WAIT:            task_wait(); ret = 0; break;
    case SYS_SLEEP:           task_sleep(a); ret = 0; break;
    case SYS_PREEMPT:         ret = preempt_call(a); break;
    case SYS_TASK_SELF:       ret = task_current()->pid; break;
    case SYS_TASK_LIST:       ret = task_list((struct task_info *)a, b); break;
    case SYS_TASK_KILL:       ret = kill_call(a, b); break;
    case SYS_TASK_PAUSE:      ret = task_pause_call(a, b); break;
    case SYS_TASK_RENAME:     ret = rename_call(a, (const char *)b); break;
    case SYS_TASK_SET_INFO:   ret = set_info_call((const char *)a); break;
    case SYS_TASK_ADD_APP:    ret = add_app_call((const char *)a); break;
    case SYS_TASK_REMOVE:     task_remove(a); ret = 0; break;

    case SYS_TICKS:           ret = timer_ticks(); break;
    case SYS_RTC:             ret = rtc_call((int *)a); break;

    case SYS_KEY:             ret = key_call(a); break;
    case SYS_MOUSE:           ret = mouse_call((struct mouse_state *)a, b); break;

    case SYS_CONSOLE_WRITE:   ret = console_write_call((const char *)a, b); break;
    case SYS_CONSOLE_COLOR:   console_set_color(a & 15, b & 15); ret = 0; break;
    case SYS_CONSOLE_CLEAR:   console_clear(); ret = 0; break;
    case SYS_CONSOLE_LOG:     ret = console_log_call((char *)a, b); break;
    case SYS_SERIAL_WRITE:    ret = serial_write_call((const char *)a, b); break;

    case SYS_SCREEN_GRAPHICS: ret = screen_graphics(); break;
    case SYS_SCREEN_TEXT:     screen_text(); ret = 0; break;
    case SYS_SCREEN_FONT:     ret = font_call((uint8_t *)a); break;

    case SYS_POWER:           ret = power_call(a); break;
    case SYS_MEM_INFO:        ret = mem_call((struct mem_info *)a); break;
    case SYS_RANDOM:          ret = random_call((uint32_t *)a, b); break;
    case SYS_PCI_DESCRIBE:    ret = describe_call(pci_describe, (char *)a, b); break;

    case SYS_NET_INFO:        ret = net_info_call((struct net_config *)a); break;
    case SYS_NET_DHCP:        ret = net_dhcp(); break;
    case SYS_NET_PING:        ret = net_ping(a, b, c); break;
    case SYS_NET_RESOLVE:     ret = resolve_call((const char *)a, (uint32_t *)b); break;
    case SYS_NET_DESCRIBE:    ret = describe_call(net_describe, (char *)a, b); break;
    case SYS_TCP_CONNECT:     ret = tcp_connect(a, b, c); break;
    case SYS_TCP_WRITE:       ret = tcp_write_call(a, (const void *)b, c); break;
    case SYS_TCP_READ:        ret = tcp_read_call(a, (void *)b, c); break;
    case SYS_TCP_CLOSE:       tcp_close(a); ret = 0; break;

    case SYS_SOUND_INFO:      ret = sb16_present(); break;
    case SYS_SOUND_CHIME:     sb16_chime(a); ret = 0; break;

    case SYS_OS_FAIL:         os_fail_call((const char *)a);
    }
    r->eax = ret;
}

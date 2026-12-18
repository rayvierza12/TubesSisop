#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "syscall.h"
#include "defs.h"

// Fetch the uint64 at addr from the current process.
int
fetchaddr(uint64 addr, uint64 *ip)
{
  struct proc *p = myproc();
  if (addr >= p->sz ||
      addr + sizeof(uint64) > p->sz) // both tests needed, in case of overflow
    return -1;
  if (copyin(p->pagetable, p->sz, (char *)ip, addr, sizeof(*ip)) != 0)
    return -1;
  return 0;
}

// Fetch the nul-terminated string at addr from the current process.
// Returns length of string, not including nul, or -1 for error.
int
fetchstr(uint64 addr, char *buf, int max)
{
  struct proc *p = myproc();
  if (copyinstr(p->pagetable, p->sz, buf, addr, max) < 0)
    return -1;
  return strlen(buf);
}

static uint64
argraw(int n)
{
  struct proc *p = myproc();
  switch (n) {
  case 0:
    return p->trapframe->a0;
  case 1:
    return p->trapframe->a1;
  case 2:
    return p->trapframe->a2;
  case 3:
    return p->trapframe->a3;
  case 4:
    return p->trapframe->a4;
  case 5:
    return p->trapframe->a5;
  }
  panic("argraw");
  return -1;
}

// Fetch the nth 32-bit system call argument.
void
argint(int n, int *ip)
{
  *ip = argraw(n);
}

// Retrieve an argument as a pointer.
// Doesn't check for legality, since
// copyin/copyout will do that.
void
argaddr(int n, uint64 *ip)
{
  *ip = argraw(n);
}

// Fetch the nth word-sized system call argument as a null-terminated string.
// Copies into buf, at most max.
// Returns string length if OK (not including nul), -1 if error.
int
argstr(int n, char *buf, int max)
{
  uint64 addr;
  argaddr(n, &addr);
  return fetchstr(addr, buf, max);
}

// Prototypes for the functions that handle system calls.
extern uint64 sys_fork(void);
extern uint64 sys_exit(void);
extern uint64 sys_wait(void);
extern uint64 sys_pipe(void);
extern uint64 sys_read(void);
extern uint64 sys_kill(void);
extern uint64 sys_exec(void);
extern uint64 sys_fstat(void);
extern uint64 sys_chdir(void);
extern uint64 sys_dup(void);
extern uint64 sys_getpid(void);
extern uint64 sys_sbrk(void);
extern uint64 sys_pause(void);
extern uint64 sys_uptime(void);
extern uint64 sys_open(void);
extern uint64 sys_write(void);
extern uint64 sys_mknod(void);
extern uint64 sys_unlink(void);
extern uint64 sys_link(void);
extern uint64 sys_mkdir(void);
extern uint64 sys_close(void);
extern uint64 sys_sync(void);
extern uint64 sys_ps(void);
extern uint64 sys_syscount(void);
extern uint64 sys_sem_init(void);
extern uint64 sys_sem_wait(void);
extern uint64 sys_sem_post(void);
extern uint64 sys_sbuf_reset(void);
extern uint64 sys_sbuf_put(void);
extern uint64 sys_sbuf_get(void);
extern uint64 sys_sbuf_stats(void);
extern uint64 sys_banker_init(void);
extern uint64 sys_banker_request(void);
extern uint64 sys_banker_status(void);

// An array mapping syscall numbers from syscall.h
// to the function that handles the system call.
static uint64 (*syscalls[])(void) = {
  // clang-format off
  [SYS_fork]    = sys_fork,
  [SYS_exit]    = sys_exit,
  [SYS_wait]    = sys_wait,
  [SYS_pipe]    = sys_pipe,
  [SYS_read]    = sys_read,
  [SYS_kill]    = sys_kill,
  [SYS_exec]    = sys_exec,
  [SYS_fstat]   = sys_fstat,
  [SYS_chdir]   = sys_chdir,
  [SYS_dup]     = sys_dup,
  [SYS_getpid]  = sys_getpid,
  [SYS_sbrk]    = sys_sbrk,
  [SYS_pause]   = sys_pause,
  [SYS_uptime]  = sys_uptime,
  [SYS_open]    = sys_open,
  [SYS_write]   = sys_write,
  [SYS_mknod]   = sys_mknod,
  [SYS_unlink]  = sys_unlink,
  [SYS_link]    = sys_link,
  [SYS_mkdir]   = sys_mkdir,
  [SYS_close]   = sys_close,
  [SYS_sync]    = sys_sync,
  [SYS_ps]         = sys_ps,
  [SYS_syscount]   = sys_syscount,
  [SYS_sem_init]   = sys_sem_init,
  [SYS_sem_wait]   = sys_sem_wait,
  [SYS_sem_post]   = sys_sem_post,
  [SYS_sbuf_reset] = sys_sbuf_reset,
  [SYS_sbuf_put]   = sys_sbuf_put,
  [SYS_sbuf_get]       = sys_sbuf_get,
  [SYS_sbuf_stats]     = sys_sbuf_stats,
  [SYS_banker_init]    = sys_banker_init,
  [SYS_banker_request] = sys_banker_request,
  [SYS_banker_status]  = sys_banker_status,
  // clang-format on
};

static char *syscall_names[] = {
  // clang-format off
  [SYS_fork]     = "fork",
  [SYS_exit]     = "exit",
  [SYS_wait]     = "wait",
  [SYS_pipe]     = "pipe",
  [SYS_read]     = "read",
  [SYS_kill]     = "kill",
  [SYS_exec]     = "exec",
  [SYS_fstat]    = "fstat",
  [SYS_chdir]    = "chdir",
  [SYS_dup]      = "dup",
  [SYS_getpid]   = "getpid",
  [SYS_sbrk]     = "sbrk",
  [SYS_pause]    = "pause",
  [SYS_uptime]   = "uptime",
  [SYS_open]     = "open",
  [SYS_write]    = "write",
  [SYS_mknod]    = "mknod",
  [SYS_unlink]   = "unlink",
  [SYS_link]     = "link",
  [SYS_mkdir]    = "mkdir",
  [SYS_close]    = "close",
  [SYS_sync]     = "sync",
  [SYS_ps]         = "ps",
  [SYS_syscount]   = "syscount",
  [SYS_sem_init]   = "sem_init",
  [SYS_sem_wait]   = "sem_wait",
  [SYS_sem_post]   = "sem_post",
  [SYS_sbuf_reset] = "sbuf_reset",
  [SYS_sbuf_put]   = "sbuf_put",
  [SYS_sbuf_get]       = "sbuf_get",
  [SYS_sbuf_stats]     = "sbuf_stats",
  [SYS_banker_init]    = "banker_init",
  [SYS_banker_request] = "banker_request",
  [SYS_banker_status]  = "banker_status",
  // clang-format on
};

static uint64 syscall_counts[NELEM(syscalls)];

// Copy syscall statistics (number, name, call count) into user buffer addr,
// up to max entries. Returns number of entries copied, or -1 on error.
int
ksyscount(uint64 addr, int max)
{
  struct proc *p = myproc();
  struct syscount_info info;
  int i, count = 0;

  if (max < 0)
    return -1;

  for (i = 1; i < NELEM(syscalls) && count < max; i++) {
    if (syscalls[i] == 0)
      continue;
    memset(&info, 0, sizeof(info));
    info.num = i;
    if (i < NELEM(syscall_names) && syscall_names[i])
      safestrcpy(info.name, syscall_names[i], sizeof(info.name));
    else
      safestrcpy(info.name, "unknown", sizeof(info.name));
    info.count = __atomic_load_n(&syscall_counts[i], __ATOMIC_RELAXED);

    uint64 dst = addr + (uint64)count * sizeof(info);
    if (dst < addr)
      return -1;
    if (copyout(p->pagetable, p->sz, dst, (char *)&info, sizeof(info)) < 0)
      return -1;
    count++;
  }

  return count;
}

void
syscall(void)
{
  int num;
  struct proc *p = myproc();

  num = p->trapframe->a7;
  if (num > 0 && num < NELEM(syscalls) && syscalls[num]) {
    __atomic_fetch_add(&syscall_counts[num], 1, __ATOMIC_RELAXED);
    // Use num to lookup the system call function for num, call it,
    // and store its return value in p->trapframe->a0
    p->trapframe->a0 = syscalls[num]();
  } else {
    printk("%d %s: unknown sys call %d\n", p->pid, p->name, num);
    p->trapframe->a0 = -1;
  }
}

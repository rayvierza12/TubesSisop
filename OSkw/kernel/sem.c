#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "sem.h"

static struct sem sems[NSEM];

static struct {
  int data[SBUF_SIZE];
  int in;
  int out;
  int count;
  int produced;
  int consumed;
  int overflows;
  int underflows;
  int sum_produced;
  int sum_consumed;
} sbuf;

void
seminit(void)
{
  for (int i = 0; i < NSEM; i++) {
    initlock(&sems[i].lock, "sem");
    sems[i].value = 0;
    sems[i].in_use = 0;
  }
  memset(&sbuf, 0, sizeof(sbuf));
}

int
ksem_init(int id, int value)
{
  if (id < 0 || id >= NSEM || value < 0)
    return -1;

  struct sem *s = &sems[id];
  acquire(&s->lock);
  s->value = value;
  s->in_use = 1;
  release(&s->lock);
  return 0;
}

// P operation: decrement semaphore, sleeping if value <= 0.
int
ksem_wait(int id)
{
  if (id < 0 || id >= NSEM)
    return -1;

  struct sem *s = &sems[id];
  acquire(&s->lock);
  if (!s->in_use) {
    release(&s->lock);
    return -1;
  }
  while (s->value <= 0) {
    if (killed(myproc())) {
      release(&s->lock);
      return -1;
    }
    sleep_prepare(s);
    release(&s->lock);
    sleep();
    acquire(&s->lock);
    if (!s->in_use) {
      release(&s->lock);
      return -1;
    }
  }
  s->value--;
  release(&s->lock);
  return 0;
}

// V operation: increment semaphore and wake any waiting processes.
int
ksem_post(int id)
{
  if (id < 0 || id >= NSEM)
    return -1;

  struct sem *s = &sems[id];
  acquire(&s->lock);
  if (!s->in_use) {
    release(&s->lock);
    return -1;
  }
  s->value++;
  wakeup(s);
  release(&s->lock);
  return 0;
}

int
ksbuf_reset(void)
{
  memset(&sbuf, 0, sizeof(sbuf));
  return SBUF_SIZE;
}

// Intentionally lock-free so callers must synchronize via semaphores.
int
ksbuf_put(int item)
{
  int pos = sbuf.in;
  int c = sbuf.count;
  int prod = sbuf.produced;
  int sum = sbuf.sum_produced;

  if (c >= SBUF_SIZE)
    sbuf.overflows++;

  sbuf.data[pos] = item;
  yield();
  sbuf.in = (pos + 1) % SBUF_SIZE;
  sbuf.count = c + 1;
  sbuf.produced = prod + 1;
  sbuf.sum_produced = sum + item;
  return 0;
}

int
ksbuf_get(void)
{
  int pos = sbuf.out;
  int c = sbuf.count;
  int cons = sbuf.consumed;
  int sum = sbuf.sum_consumed;

  if (c <= 0)
    sbuf.underflows++;

  int item = sbuf.data[pos];
  sbuf.data[pos] = 0;
  yield();
  sbuf.out = (pos + 1) % SBUF_SIZE;
  sbuf.count = c - 1;
  sbuf.consumed = cons + 1;
  sbuf.sum_consumed = sum + item;
  return item;
}

int
ksbuf_stats(uint64 addr)
{
  struct proc *p = myproc();
  struct sbuf_stats st;

  memset(&st, 0, sizeof(st));
  st.capacity = SBUF_SIZE;
  st.count = sbuf.count;
  st.produced = sbuf.produced;
  st.consumed = sbuf.consumed;
  st.overflows = sbuf.overflows;
  st.underflows = sbuf.underflows;
  st.sum_produced = sbuf.sum_produced;
  st.sum_consumed = sbuf.sum_consumed;

  if (copyout(p->pagetable, p->sz, addr, (char *)&st, sizeof(st)) < 0)
    return -1;
  return 0;
}

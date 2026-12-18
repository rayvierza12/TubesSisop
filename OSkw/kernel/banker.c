#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "banker.h"

static struct banker bstate;

static void
load_default_scenario(void)
{
  static const int def_alloc[BANKER_NP][BANKER_NR] = {
    {0, 1, 0},
    {2, 0, 0},
    {3, 0, 2},
    {2, 1, 1},
    {0, 0, 2},
  };
  static const int def_max[BANKER_NP][BANKER_NR] = {
    {7, 5, 3},
    {3, 2, 2},
    {9, 0, 2},
    {2, 2, 2},
    {4, 3, 3},
  };
  static const int def_avail[BANKER_NR] = {3, 3, 2};

  bstate.nprocs = BANKER_NP;
  bstate.nres = BANKER_NR;

  for (int j = 0; j < BANKER_NR; j++)
    bstate.available[j] = def_avail[j];

  for (int i = 0; i < BANKER_NP; i++) {
    for (int j = 0; j < BANKER_NR; j++) {
      bstate.allocation[i][j] = def_alloc[i][j];
      bstate.max[i][j] = def_max[i][j];
      bstate.need[i][j] = def_max[i][j] - def_alloc[i][j];
    }
  }
}

// Check if current state is safe; caller must hold bstate.lock.
// If safe, writes the safe execution order into seq[] and returns 1.
static int
safety_check(int seq[BANKER_NP])
{
  int work[BANKER_NR];
  int finish[BANKER_NP];
  int count = 0;

  for (int j = 0; j < bstate.nres; j++)
    work[j] = bstate.available[j];
  for (int i = 0; i < bstate.nprocs; i++)
    finish[i] = 0;

  while (count < bstate.nprocs) {
    int found = 0;
    for (int i = 0; i < bstate.nprocs; i++) {
      if (finish[i])
        continue;
      int can_run = 1;
      for (int j = 0; j < bstate.nres; j++) {
        if (bstate.need[i][j] > work[j]) {
          can_run = 0;
          break;
        }
      }
      if (can_run) {
        for (int j = 0; j < bstate.nres; j++)
          work[j] += bstate.allocation[i][j];
        finish[i] = 1;
        seq[count++] = i;
        found = 1;
      }
    }
    if (!found)
      return 0;
  }

  return 1;
}

void
bankerinit(void)
{
  initlock(&bstate.lock, "banker");
  acquire(&bstate.lock);
  load_default_scenario();
  release(&bstate.lock);
}

int
kbanker_init(void)
{
  acquire(&bstate.lock);
  load_default_scenario();
  release(&bstate.lock);
  return 0;
}

// Process a resource request for process pid.
// Returns:
//   0 : granted (state remains safe)
//  -1 : invalid argument or copy error
//  -2 : request exceeds Need
//  -3 : request exceeds Available
//  -4 : unsafe state (allocation rolled back)
int
kbanker_request(int pid, uint64 req_addr)
{
  struct proc *p = myproc();
  int req[BANKER_NR];
  int seq[BANKER_NP];

  if (copyin(p->pagetable, p->sz, (char *)req, req_addr, sizeof(req)) < 0)
    return -1;

  for (int j = 0; j < BANKER_NR; j++) {
    if (req[j] < 0)
      return -1;
  }

  acquire(&bstate.lock);

  if (pid < 0 || pid >= bstate.nprocs) {
    release(&bstate.lock);
    return -1;
  }

  for (int j = 0; j < bstate.nres; j++) {
    if (req[j] > bstate.need[pid][j]) {
      release(&bstate.lock);
      return -2;
    }
  }

  for (int j = 0; j < bstate.nres; j++) {
    if (req[j] > bstate.available[j]) {
      release(&bstate.lock);
      return -3;
    }
  }

  // Tentatively allocate resources.
  for (int j = 0; j < bstate.nres; j++) {
    bstate.available[j] -= req[j];
    bstate.allocation[pid][j] += req[j];
    bstate.need[pid][j] -= req[j];
  }

  if (!safety_check(seq)) {
    // Rollback tentative allocation to prevent deadlock.
    for (int j = 0; j < bstate.nres; j++) {
      bstate.available[j] += req[j];
      bstate.allocation[pid][j] -= req[j];
      bstate.need[pid][j] += req[j];
    }
    release(&bstate.lock);
    return -4;
  }

  release(&bstate.lock);
  return 0;
}

int
kbanker_status(uint64 addr)
{
  struct proc *p = myproc();
  struct banker_state st;

  memset(&st, 0, sizeof(st));

  acquire(&bstate.lock);
  st.nprocs = bstate.nprocs;
  st.nres = bstate.nres;
  for (int j = 0; j < bstate.nres; j++)
    st.available[j] = bstate.available[j];
  for (int i = 0; i < bstate.nprocs; i++) {
    for (int j = 0; j < bstate.nres; j++) {
      st.allocation[i][j] = bstate.allocation[i][j];
      st.max[i][j] = bstate.max[i][j];
      st.need[i][j] = bstate.need[i][j];
    }
  }
  st.safe = safety_check(st.safe_seq);
  release(&bstate.lock);

  if (copyout(p->pagetable, p->sz, addr, (char *)&st, sizeof(st)) < 0)
    return -1;
  return 0;
}

#ifndef KERNEL_BANKER_H
#define KERNEL_BANKER_H

struct banker {
  struct spinlock lock;
  int nprocs;
  int nres;
  int available[BANKER_NR];
  int allocation[BANKER_NP][BANKER_NR];
  int max[BANKER_NP][BANKER_NR];
  int need[BANKER_NP][BANKER_NR];
};

#endif

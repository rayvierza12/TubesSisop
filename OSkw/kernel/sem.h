#ifndef KERNEL_SEM_H
#define KERNEL_SEM_H

#define NSEM      32
#define SBUF_SIZE 5

struct sem {
  struct spinlock lock;
  int value;
  int in_use;
};

#endif

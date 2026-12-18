typedef unsigned int uint;
typedef unsigned short ushort;
typedef unsigned char uchar;

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned long uint64;

typedef uint64 pde_t;

struct procinfo {
  int pid;
  char state[16];
  char name[16];
};

struct syscount_info {
  int num;
  char name[16];
  uint64 count;
};

struct sbuf_stats {
  int capacity;
  int count;
  int produced;
  int consumed;
  int overflows;
  int underflows;
  int sum_produced;
  int sum_consumed;
};

#define BANKER_NP 5
#define BANKER_NR 3

struct banker_state {
  int nprocs;
  int nres;
  int safe;
  int available[BANKER_NR];
  int allocation[BANKER_NP][BANKER_NR];
  int max[BANKER_NP][BANKER_NR];
  int need[BANKER_NP][BANKER_NR];
  int safe_seq[BANKER_NP];
};

#include "kernel/types.h"
#include "user/user.h"

#define NPROD          2
#define NCONS          2
#define ITEMS_PER_PROC 10

#define SEM_MUTEX 0
#define SEM_EMPTY 1
#define SEM_FULL  2

struct cons_result {
  int sum;
  int nonzero;
};

static void
run_producer(int id, int use_sem)
{
  for (int i = 0; i < ITEMS_PER_PROC; i++) {
    int item = id * ITEMS_PER_PROC + i + 1;
    if (use_sem) {
      sem_wait(SEM_EMPTY);
      sem_wait(SEM_MUTEX);
      sbuf_put(item);
      sem_post(SEM_MUTEX);
      sem_post(SEM_FULL);
    } else {
      sbuf_put(item);
    }
  }
  exit(0);
}

static void
run_consumer(int write_fd, int use_sem)
{
  struct cons_result res = {0, 0};

  for (int i = 0; i < ITEMS_PER_PROC; i++) {
    int item;
    if (use_sem) {
      sem_wait(SEM_FULL);
      sem_wait(SEM_MUTEX);
      item = sbuf_get();
      sem_post(SEM_MUTEX);
      sem_post(SEM_EMPTY);
    } else {
      item = sbuf_get();
    }
    res.sum += item;
    if (item > 0)
      res.nonzero++;
  }

  write(write_fd, &res, sizeof(res));
  close(write_fd);
  exit(0);
}

static void
run_mode(int use_sem)
{
  int total_items = NPROD * ITEMS_PER_PROC;
  int expected_sum = (total_items * (total_items + 1)) / 2;
  int cap = sbuf_reset();
  int pfd[2];

  if (pipe(pfd) < 0) {
    fprintf(2, "demo_sem: pipe failed\n");
    exit(1);
  }

  if (use_sem) {
    if (sem_init(SEM_MUTEX, 1) < 0 || sem_init(SEM_EMPTY, cap) < 0 ||
        sem_init(SEM_FULL, 0) < 0) {
      fprintf(2, "demo_sem: sem_init failed\n");
      exit(1);
    }
    printf("\n=== Mode 2: Dengan Counting Semaphore (Sinkron) ===\n");
  } else {
    printf("\n=== Mode 1: Tanpa Semaphore (Race Condition) ===\n");
  }

  for (int i = 0; i < NPROD; i++) {
    int pid = fork();
    if (pid < 0) {
      fprintf(2, "demo_sem: fork producer failed\n");
      exit(1);
    }
    if (pid == 0) {
      close(pfd[0]);
      close(pfd[1]);
      run_producer(i, use_sem);
    }
  }

  for (int i = 0; i < NCONS; i++) {
    int pid = fork();
    if (pid < 0) {
      fprintf(2, "demo_sem: fork consumer failed\n");
      exit(1);
    }
    if (pid == 0) {
      close(pfd[0]);
      run_consumer(pfd[1], use_sem);
    }
  }

  close(pfd[1]);

  int user_sum = 0;
  int user_nonzero = 0;
  for (int i = 0; i < NCONS; i++) {
    struct cons_result res;
    if (read(pfd[0], &res, sizeof(res)) != sizeof(res)) {
      fprintf(2, "demo_sem: read pipe failed\n");
      exit(1);
    }
    user_sum += res.sum;
    user_nonzero += res.nonzero;
  }
  close(pfd[0]);

  for (int i = 0; i < NPROD + NCONS; i++)
    wait(0);

  struct sbuf_stats st;
  if (sbuf_stats(&st) < 0) {
    fprintf(2, "demo_sem: sbuf_stats failed\n");
    exit(1);
  }

  printf("Kapasitas buffer     : %d slot\n", st.capacity);
  printf("Target item / sum    : %d item / %d\n", total_items, expected_sum);
  printf("Kernel produced      : %d (sum=%d)\n", st.produced, st.sum_produced);
  printf("Kernel consumed      : %d (sum=%d)\n", st.consumed, st.sum_consumed);
  printf("Kernel buffer akhir  : count=%d, overflow=%d, underflow=%d\n",
         st.count, st.overflows, st.underflows);
  printf("User consumer terima : %d item valid (sum=%d)\n", user_nonzero,
         user_sum);

  int ok = (st.produced == total_items && st.consumed == total_items &&
            st.count == 0 && st.overflows == 0 && st.underflows == 0 &&
            st.sum_produced == expected_sum && st.sum_consumed == expected_sum &&
            user_nonzero == total_items && user_sum == expected_sum);

  if (ok)
    printf("HASIL: SINKRON & AMAN (tidak ada race condition)\n");
  else
    printf("HASIL: RACE CONDITION TERDETEKSI (data hilang/korup)\n");
}

int
main(int argc, char *argv[])
{
  printf("Demo Producer-Consumer (2 Producer x 10 item, 2 Consumer x 10 item)\n");
  run_mode(0);
  run_mode(1);
  exit(0);
}

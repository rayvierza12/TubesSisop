#include "kernel/types.h"
#include "user/user.h"

static void
print_vec(const int v[BANKER_NR])
{
  printf("[%d, %d, %d]", v[0], v[1], v[2]);
}

static void
print_state(const struct banker_state *st)
{
  printf("Available : ");
  print_vec(st->available);
  printf("\n");
  printf("Proc  Allocation   Max          Need\n");
  for (int i = 0; i < st->nprocs; i++) {
    printf("P%d    ", i);
    print_vec(st->allocation[i]);
    printf("    ");
    print_vec(st->max[i]);
    printf("    ");
    print_vec(st->need[i]);
    printf("\n");
  }
  if (st->safe) {
    printf("Safety    : SAFE, sequence = <");
    for (int i = 0; i < st->nprocs; i++)
      printf("P%d%s", st->safe_seq[i], i + 1 < st->nprocs ? ", " : "");
    printf(">\n");
  } else {
    printf("Safety    : UNSAFE\n");
  }
}

static void
report_request(int pid, int req[BANKER_NR])
{
  int rc = banker_request(pid, req);

  printf("Request P%d = ", pid);
  print_vec(req);
  printf("\n");

  if (rc == 0) {
    printf("Hasil     : DISETUJUI (state tetap SAFE)\n");
  } else if (rc == -2) {
    printf("Hasil     : DITOLAK (request melebihi Need)\n");
  } else if (rc == -3) {
    printf("Hasil     : DITOLAK (request melebihi Available)\n");
  } else if (rc == -4) {
    printf("Hasil     : DITOLAK (UNSAFE -> rollback dilakukan, cegah deadlock)\n");
  } else {
    printf("Hasil     : ERROR (rc=%d)\n", rc);
  }
}

int
main(int argc, char *argv[])
{
  struct banker_state st;
  int safe_req[BANKER_NR] = {1, 0, 2};
  int unsafe_req[BANKER_NR] = {0, 2, 0};

  if (banker_init() < 0) {
    fprintf(2, "demo_banker: banker_init failed\n");
    exit(1);
  }

  printf("=== 1. Kondisi Awal (Safe State) ===\n");
  if (banker_status(&st) < 0) {
    fprintf(2, "demo_banker: banker_status failed\n");
    exit(1);
  }
  print_state(&st);

  printf("\n=== 2. Skenario Safe Request ===\n");
  report_request(1, safe_req);
  if (banker_status(&st) < 0) {
    fprintf(2, "demo_banker: banker_status failed\n");
    exit(1);
  }
  print_state(&st);

  printf("\n=== 3. Skenario Unsafe Request ===\n");
  report_request(0, unsafe_req);
  if (banker_status(&st) < 0) {
    fprintf(2, "demo_banker: banker_status failed\n");
    exit(1);
  }
  print_state(&st);

  exit(0);
}

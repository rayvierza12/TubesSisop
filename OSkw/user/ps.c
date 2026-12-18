#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

static struct procinfo procs[NPROC];

static void
print_int_pad(int n, int width)
{
  int len = 1;
  int tmp = n;

  if (tmp < 0) {
    len++;
    tmp = -tmp;
  }
  while (tmp >= 10) {
    len++;
    tmp /= 10;
  }

  printf("%d", n);
  for (int i = len; i < width; i++)
    printf(" ");
}

static void
print_str_pad(const char *s, int width)
{
  int len = strlen(s);

  printf("%s", s);
  for (int i = len; i < width; i++)
    printf(" ");
}

int
main(int argc, char *argv[])
{
  int n = ps(procs, NPROC);
  if (n < 0) {
    fprintf(2, "ps: failed\n");
    exit(1);
  }

  printf("PID   STATE     NAME\n");
  for (int i = 0; i < n; i++) {
    print_int_pad(procs[i].pid, 6);
    print_str_pad(procs[i].state, 10);
    printf("%s\n", procs[i].name);
  }
  exit(0);
}

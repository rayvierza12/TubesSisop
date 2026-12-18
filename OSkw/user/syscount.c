#include "kernel/types.h"
#include "user/user.h"

#define MAX_SYSCALLS 64

static struct syscount_info stats[MAX_SYSCALLS];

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
  int n = syscount(stats, MAX_SYSCALLS);
  if (n < 0) {
    fprintf(2, "syscount: failed\n");
    exit(1);
  }

  printf("SYSCALL         COUNT\n");
  for (int i = 0; i < n; i++) {
    if (stats[i].count == 0)
      continue;
    print_str_pad(stats[i].name, 16);
    printf("%lu\n", stats[i].count);
  }
  exit(0);
}

#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

struct TT {
    int a;
    int b;
} TT1;

int main() {
    pid_t pid;

    // if ((pid == fork()) < 0) return -1;
    // else if (pid != 0) exit(0);

    TT1.a = 1;

    printf("%d\n", TT1.a);

    setsid();
}
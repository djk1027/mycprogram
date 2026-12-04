#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <string.h>

void handler(int sig)
{
    printf("\n[handler] SIGALRM 발생!\n");
}

int main()
{
    char buf[100];

    signal(SIGALRM, handler);

    printf("5초 안에 아무거나 입력하세요.\n");

    alarm(5);

    ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));

    alarm(0);

    if (n == -1) {
        printf("read 실패\n");
        printf("errno = %d (%s)\n", errno, strerror(errno));

        if (errno == EINTR)
            printf("=> timeout!\n");
    } else {
        printf("입력 성공 (%ld bytes)\n", n);
        write(STDOUT_FILENO, buf, n);
    }

    return 0;
}

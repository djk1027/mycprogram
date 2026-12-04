#include <stdio.h>
#include <stdlib.h>

int f1(int a, int b) {
    return a+b;
}

int main(void) {
    int (*f_ptr)(int, int);
    f_ptr = f1;

    int x = f_ptr(1, 2);

    printf("%d\n", x);
    return 0;
}
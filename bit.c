#include <stdio.h>
#include <stdlib.h>

void printBinary(int n) {
    for (int i = 31; i >= 0; i--) {
        int bit = (n >> i) & 1;
        printf("%d", bit);
        
        if (i % 4 == 0) printf(" ");
    }
    printf("\n");
}

int main() {
    int a = 10;

    printBinary(a << 1);
    return 0;
}
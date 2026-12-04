#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef char *sds;

int main(void) {
    FILE *f;
    char buf[100] = "12312312\0";
    
    f = fopen("KKFILE", "wb");
    fwrite(buf, 1, sizeof(buf), f);
    fclose(f);

    printf("%d\n", 1<<5);

    sds str="123123";

    printf("%s\n", str);

    return 0;
}
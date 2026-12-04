#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    FILE *fp = fopen(argv[1], "r");
    
    if (fp == NULL) {
        printf("파일을 열 수 없습니다.\n");
        return 1;
    }
    else {
        char buffer[256];

        while (fgets(buffer, sizeof(buffer), fp) != NULL) {
            printf("%s", buffer);
        }
        
        fclose(fp);
        return 0;
    }
}

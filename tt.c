#include <stdio.h>
char n[30];
char *gamja(){
    gets(n);
    return n;
}
int main() {
    char *p1=gamja();
    char *p2=gamja();
    char *p3=gamja();
    printf("%s\\n", p1);
    printf("%s\\n", p2);
    printf("%s\\n", p3);
    return 0;
}

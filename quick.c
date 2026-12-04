#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int a[1000];
int cnt;
int time=0;
int key, ii, jj;

void swap(int *a, int *b) {
        int temp = *a;
        *a = *b;
        *b = temp;
}

void quick_sort(int start, int end) {
        if (start >= end) return;
        int key = start, i = start + 1, j = end, temp;

        while (i <= j) {
                while (i <= end && a[i] <= a[key]) {
                        i++;
                        test_print(key, i, j, start, end, "i <= end && a[i] <= a[key]", 1);
                }
                while (j > start && a[j] >= a[key]) {
                        j--;
                        test_print(key, i, j, start, end, "j > start && a[j] >= a[key]", 2);
                }

                if (i > j) {
                        swap(&a[key], &a[j]);
                        test_print(key, i, j, start, end, "i > j", 3);
                }
                else {
                        swap(&a[i], &a[j]);
                        test_print(key, i, j, start, end, "i <= j", 4);
                }

                //test_print(key, i, j);
        }

        quick_sort(start, j - 1);
        quick_sort(j + 1, end);
}

void test_print(int key, int ii, int jj, int start, int end, const char* task, int move) {
        int i,j;
        printf("\033[2J\033[H");
        time++;
        printf("%d times\n\n", time);
        printf("key : ■, i : ▣, j : ▤, start, end : ▩\n");
        printf("key : %d, i : %d, j : %d, start : %d, end : %d\n\n", key, ii , jj, start, end);
        printf("%s\n\n", task);
        for (i = 0 ; i < cnt ; i++) {
                printf("%3d ", i);
                for (j = 0 ; j < a[i] ; j++) {
                        if (i == key) printf("■");
                        else if (i == ii) printf("▣");
                        else if (i == jj) printf("▤");
                        else if (i == start || i == end) printf("▩");
                        else printf("□");
                }
                if (i == key) printf(" key");
                if (i == ii) printf(" i");
                if (i == jj) printf(" j");
                if (i == start) printf(" start");
                if (i == end) printf(" end");

                if (move == 1 && i == ii) printf(" (i++)");
                else if (move == 2 && i == jj) printf(" (j--)");
                else if (move == 3 && (i == key || i == jj)) printf(" (swap[key, j])");
                else if (move == 4 && (i == ii || i == jj)) printf(" (swap[i, j])");

                printf("\n");
        }
        if(move >= 3) usleep(500000);
        else usleep(500000);
}

void main(int argc, char* argv[])
{
        int i;
        for (i = 1 ; i < argc ; i++) {
                a[i-1] = atoi(argv[i]);
        }

        cnt = argc-1;
        test_print(-1, -1, -1, -1, -1, "", -1);

        quick_sort(0, cnt-1);
        exit(0);
}

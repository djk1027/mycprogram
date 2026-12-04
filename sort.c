#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

int a[1000];
int b[1000];
int c[1000];

int cnt;
int times = 0;
int key, ii, jj;
int done_quick = 0;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t q_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t b_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t m_cond = PTHREAD_COND_INITIALIZER;

int state = 0;
int q_done = 0, b_done = 0, m_done = 0;

void swap(int *a, int *b) {
        int temp = *a;
        *a = *b;
        *b = temp;
}

void* quick_sort_thread(void* arg) {
        quick_sort(arg);
        q_done = times;
        if (q_done > 0 && b_done > 0 && m_done > 0) {
                quick_print(-1, -1, -1, -1, -1, "done", -1);
        }
        return;
}

void quick_sort(void* arg) {
        void** args = (void**)arg;
        int start = *(int*)args[0];
        int end = *(int*)args[1];

        if (start >= end) return;
        int key = start, i = start + 1, j = end, temp;

        while (i <= j) {
                //quick_print(key, i, j, start, end, "i <= j (main loop)", -1);

                while (i <= end && a[i] <= a[key]) {
                        i++;
                        quick_print(key, i, j, start, end, "i <= end && a[i] <= a[key]", 1);
                }
                while (j > start && a[j] >= a[key]) {
                        j--;
                        quick_print(key, i, j, start, end, "j > start && a[j] >= a[key]", 2);
                }

                if (i > j) {
                        swap(&a[key], &a[j]);
                        quick_print(key, i, j, start, end, "i > j", 3);
                }
                else {
                        swap(&a[i], &a[j]);
                        quick_print(key, i, j, start, end, "i <= j", 4);
                }
        }

        int rec_1 = j-1;
        int rec_2 = j+1;

        void* args_1[2] = { &start, &rec_1 };
        void* args_2[2] = { &rec_2, &end };

        quick_sort(args_1);
        quick_sort(args_2);
}

void quick_print(int key, int ii, int jj, int start, int end, const char* task, int move) {
        pthread_mutex_lock(&lock);
        while (state != 0) {
                pthread_cond_wait(&q_cond, &lock);
        }

        int i,j;

        printf("\033[H\033[J");
        printf("<quick>\n");
        times++;

        if (q_done == 0) {
                printf("%d times\n\n", times);
        }
        else printf("%d times (done)\n\n", q_done);

        printf("key : ■, i : ▣, j : ▤, start, end : ▩\n");
        printf("key : %d, i : %d, j : %d, start : %d, end : %d\n\n", key, ii , jj, start, end);
        printf("%s\n\n", task);
        for (i = 0 ; i < cnt ; i++) {
                printf("%3d ", i);
                for (j = 0 ; j < a[i] ; j++) {
                        if (i == key) printf("■");
                        else if (i == ii) printf("▣");
                        else if (i == jj) printf("▤"); else if (i == start || i == end) printf("▩");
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
        //if(move >= 3) usleep(500000);
        //else usleep(500000);

        state = 1;
        pthread_cond_signal(&b_cond);
        pthread_mutex_unlock(&lock);

        if (b_done > 0) {
                print_bubble(-1, -1, "done", -1);
        }
}

void* bubble() {
        int i=0,j=0;
        int tmp;

        for (i = 0; i < cnt ; i++)
        {
                print_bubble(j, j+1, "loop i", 0);

                for (j = 0; j < cnt-1-i; j++)
                {
                        print_bubble(j, j+1, "loop j", 0);

                        if (b[j] > b[j + 1])
                        {
                                tmp = b[j];
                                b[j] = b[j+1];
                                b[j+1] = tmp;

                                print_bubble(j, j+1, "[j] > b[j + 1]", 1);
                        }
                }
        }
        b_done = times;
        if (q_done > 0 && b_done > 0 && m_done > 0) {
                print_bubble(-1, -1, "done", -1);
        }
}

void print_bubble(int ii, int jj, const char* task, int move) {
        pthread_mutex_lock(&lock);
        while (state != 1) {
                pthread_cond_wait(&b_cond, &lock);
        }

        int i,j;
        //printf("\033[2J\033[H");
        //times++;
        printf("\n\n<bubble>\n");
        if (b_done == 0) {
                printf("%d times\n\n", times);
        }
        else printf("%d times (done)\n\n", b_done);
        printf("i : ▣, j : ▤\n");
        printf("i : %d, j : %d\n\n", ii , jj);
        printf("%s\n\n", task);

        for (i = 0; i < cnt; i++) {
                printf("%3d ", i);
                for (j = 0; j < b[i]; j++) {
                        if (i == ii) printf("▣");
                        else if (i == jj) printf("▤");
                        else printf("□");
                }
                if (move == 1 && (i == ii || i == jj)) printf(" swap[i,j]");

                printf("\n");
        }

        //if(move >= 1) usleep(500000);
        //else usleep(500000);

        state = 2;
        pthread_cond_signal(&m_cond);
        pthread_mutex_unlock(&lock);

        if (m_done > 0) {
                print_merge(-1, -1, -1, "done", -1);
        }
}

void merge(int left, int mid, int right) {
        int n1 = mid - left + 1;
        int n2 = right -mid;
        int i,j,k;

        int L[n1], R[n2];
        for (i = 0; i < n1; i++) {
                L[i] = c[left + i];
        }
        for (j = 0; j < n2; j++) {
                R[j] = c[mid + 1 + j];
        }

        i = 0, j = 0, k = left;
        while (i < n1 && j < n2) {
                if (L[i] <= R[j]) {
                        c[k] = L[i];
                        print_merge(left, right, mid, "(L[i] <= R[j]", 1);
                        i++;
                } else {
                        c[k] = R[j];
                        print_merge(left, right, mid, "(L[i] > R[j]", 2);
                        j++;
                }
                k++;
        }

        while (i < n1) {
                c[k] = L[i];
                print_merge(left, right, mid, "i < n1", 3);
                i++;
                k++;
        }

        while (j < n2) {
                c[k] = R[j];
                print_merge(left, right, mid, "i < n2", 4);
                j++;
                k++;
        }
}

void* merge_sort_thread(void* arg) {
        merge_sort(arg);
        m_done = times;

        if (q_done > 0 && b_done > 0 && m_done > 0) {
                print_merge(-1, -1, -1, "done", -1);
        }
        return;
}

void merge_sort(void* arg) {
        void** args = (void**)arg;
        int left = *(int*)args[0];
        int right = *(int*)args[1];

        if (left < right) {
                int mid = left + (right - left) / 2;
                int mid2 = left + (right - left) / 2 + 1;

                void* args_1[2] = { &left, &mid };
                void* args_2[2] = { &mid2, &right };

                merge_sort(args_1);
                merge_sort(args_2);
                merge(left, mid, right);
        }
}

void print_merge(int left, int right, int mid, const char* task, int move) {
        pthread_mutex_lock(&lock);
        while (state != 2) {
                pthread_cond_wait(&m_cond, &lock);
        }

        int i,j;
        //printf("\033[2J\033[H");
        //times++;
        printf("\n\n<merge>\n");
        if (m_done == 0) {
                printf("%d times\n\n", times);
        }
        else printf("%d times (done)\n\n", m_done);
        printf("left : ▣, right : ▤, mid : ▩\n");
        printf("left : %d, right : %d, mid : %d\n\n", left, right, mid);
        printf("%s\n\n", task);

        for (i = 0; i < cnt; i++) {
                printf("%3d ", i);
                for (j = 0; j < c[i]; j++) {
                        if (i == left) printf("▣");
                        else if (i == right) printf("▤");
                        else if (i == mid) printf("▩");
                        else printf("□");
                }
                if (i == left) printf(" left");
                if (i == right) printf(" right");
                if (i == mid) printf(" mid");
                printf("\n");
        }

        if(move >= 1) usleep(500000);
        else usleep(500000);

        state = 0;
        pthread_cond_signal(&q_cond);
        pthread_mutex_unlock(&lock);

        if (q_done > 0 && b_done > 0 && m_done > 0) {
                return;
        }
        if (q_done > 0) {
                quick_print(-1, -1, -1, -1, -1, "done", -1);
        }
}

void main(int argc, char* argv[])
{
        int i;
        pthread_t thread_quick;
        pthread_t thread_bubble;
        pthread_t thread_merge;

        for (i = 1 ; i < argc ; i++) {
                a[i-1] = atoi(argv[i]);
                b[i-1] = atoi(argv[i]);
                c[i-1] = atoi(argv[i]);
        }

        cnt = argc-1;

        int start = 0, end = cnt-1;
        void* args[2] = { &start, &end };
        pthread_create(&thread_quick, NULL, quick_sort_thread, args);
        pthread_create(&thread_bubble, NULL, bubble, NULL);
        pthread_create(&thread_merge, NULL, merge_sort_thread, args);

        pthread_join(thread_quick, NULL);
        pthread_join(thread_bubble, NULL);
        pthread_join(thread_merge, NULL);

        exit(0);
}

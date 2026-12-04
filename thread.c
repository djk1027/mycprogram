#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <immintrin.h>

int main(void) {
    clock_t start, finish;
    double duration;

    start = clock();
    
    int a = 0;

    /**********************************************************/
    int n = 100000000;
    // 1. SIMD 레지스터를 0으로 초기화 (8개의 32비트 정수 담는 통)
    __m256i sum_vec = _mm256_setzero_si256();
    __m256i one_vec = _mm256_set1_epi32(1); // 모든 칸에 1을 채움

    // 2. 8개씩 묶어서 루프 (1억 / 8 번 반복)
    for (int i = 0; i <= n - 8; i += 8) {
        sum_vec = _mm256_add_epi32(sum_vec, one_vec);
    }

    // 3. 레지스터에 나눠 담긴 8개의 값을 하나로 합치기
    int temp[8];
    _mm256_storeu_si256((__m256i*)temp, sum_vec);
    
    for (int i = 0; i < 8; i++) {
        a += temp[i];
    }

    // 남은 자투리 처리 (1억이 8로 나누어 떨어지지 않을 경우 대비)
    for (int i = (n / 8) * 8; i < n; i++) {
        a += 1;
    }
    /**********************************************************/

    /*
    for (int i=0 ; i<100000000; i++) {
        a += 1;
    }
    */

    finish = clock();
    duration = (double)(finish - start) / CLOCKS_PER_SEC;

    printf("%d\n", a);
    printf("Execution time : %f\n", duration);

    return 0;
}
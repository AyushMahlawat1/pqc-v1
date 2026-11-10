#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <windows.h>

int main() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    printf("clock_gettime: %lld sec, %ld ns\n", (long long)ts.tv_sec, (long)ts.tv_nsec);

    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    printf("QPC Frequency: %lld Hz (tick = %.2f ns)\n", (long long)freq.QuadPart, 1e9 / (double)freq.QuadPart);
    return 0;
}

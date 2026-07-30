#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int g_threshold = 50;

int compute_sum(int *values, int count)
{
    int total = 0;
    int i;
    for (i = 0; i < count; i++) {
        total += values[i];
    }
    return total;
}

int classify_reading(int value)
{
    if (value >= g_threshold) {
        return 1;
    } else {
        return 0;
    }
}

void print_summary(int sum, int high_count, int count)
{
    printf("Sensor batch summary\n");
    printf("Readings processed: %d\n", count);
    printf("Total: %d\n", sum);
    printf("Above threshold (%d): %d\n", g_threshold, high_count);
}

int main(void)
{
    int count = 5;
    int i;
    int sum;
    int high_count = 0;
    int *readings;

    readings = (int *)malloc((size_t)count * sizeof(int));
    if (readings == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    readings[0] = 42;
    readings[1] = 67;
    readings[2] = 55;
    readings[3] = 31;
    readings[4] = 80;

    sum = compute_sum(readings, count);

    for (i = 0; i < count; i++) {
        if (classify_reading(readings[i])) {
            high_count++;
        }
    }

    print_summary(sum, high_count, count);
    free(readings);
    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

#define NUM_CHARS 256

typedef struct {
    char  *data;
    long   start, end;
    unsigned long freq[NUM_CHARS];
} ThreadData;

unsigned long total[NUM_CHARS] = {0};

double get_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

void *count_chars(void *arg)
{
    ThreadData *t = (ThreadData *)arg;
    for (long i = t->start; i < t->end; ++i) {
        unsigned char c = t->data[i];
        t->freq[c]++;
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        printf("Usage: %s <file> <num_threads>\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("fopen"); return 1; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = malloc(size);
    if (!buffer) { perror("malloc"); return 1; }
    fread(buffer, 1, size, f);
    fclose(f);

    int num_threads = atoi(argv[2]);
    if (num_threads <= 0) {
        printf("num_threads must be > 0\n");
        free(buffer);
        return 1;
    }
    double start = get_seconds();

    pthread_t threads[num_threads];
    ThreadData thread_data[num_threads];
    long chunk = size / num_threads;

    for (int i = 0; i < num_threads; ++i) {
        thread_data[i].data  = buffer;
        thread_data[i].start = i * chunk;
        thread_data[i].end   = (i == num_threads - 1) ? size : (i + 1) * chunk;
        for (int j = 0; j < NUM_CHARS; ++j) thread_data[i].freq[j] = 0;
        pthread_create(&threads[i], NULL, count_chars, &thread_data[i]);
    }
    for (int i = 0; i < num_threads; ++i) {
        pthread_join(threads[i], NULL);
        for (int j = 0; j < NUM_CHARS; ++j)
            total[j] += thread_data[i].freq[j];
    }

    FILE *out = fopen("hist.txt", "w");
    if (!out) { perror("hist.txt"); free(buffer); return 1; }

    for (int i = 0; i < NUM_CHARS; ++i) {
        if (total[i] == 0) continue;

        if (i == '\n')
            fprintf(out, "\\n,%lu;", total[i]);
        else if (i >= 32 && i <= 126)
            fprintf(out, "%c,%lu;", i, total[i]);
        else
            fprintf(out, "\\x%02x,%lu;", i, total[i]);
    }

    fclose(out);
    free(buffer);

    double end = get_seconds();
    printf("Processing time: %.6f seconds\n", end - start);

    return 0;
}


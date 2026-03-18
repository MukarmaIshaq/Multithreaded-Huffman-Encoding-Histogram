#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define ASCII 256
#define MAX_CODE 256

typedef struct Node {
    unsigned char ch;
    unsigned freq;
    struct Node *left, *right;
} Node;

typedef struct {
    char *data;
    long start, end;
    char **codes;
    char *out;
    long out_size;
} ThreadArg;

Node *new_node(unsigned char ch, unsigned freq) {
    Node *n = malloc(sizeof(Node));
    n->ch = ch;
    n->freq = freq;
    n->left = n->right = NULL;
    return n;
}

Node *extract_min(Node **arr, int *size) {
    int min = 0;
    for (int i = 1; i < *size; i++)
        if (arr[i]->freq < arr[min]->freq)
            min = i;
    Node *res = arr[min];
    arr[min] = arr[--(*size)];
    return res;
}

Node *build_tree(unsigned freq[]) {
    Node *nodes[ASCII];
    int size = 0;

    for (int i = 0; i < ASCII; i++)
        if (freq[i])
            nodes[size++] = new_node(i, freq[i]);

    while (size > 1) {
        Node *a = extract_min(nodes, &size);
        Node *b = extract_min(nodes, &size);
        Node *p = new_node(0, a->freq + b->freq);
        p->left = a;
        p->right = b;
        nodes[size++] = p;
    }
    return nodes[0];
}

void gen_codes(Node *root, char *buf, int depth, char **codes) {
    if (!root) return;

    if (!root->left && !root->right) {
        buf[depth] = '\0';
        codes[root->ch] = strdup(buf);
        return;
    }

    buf[depth] = '0';
    gen_codes(root->left, buf, depth + 1, codes);

    buf[depth] = '1';
    gen_codes(root->right, buf, depth + 1, codes);
}

void save_codes(char **codes, char *file) {
    FILE *fp = fopen(file, "w");
    for (int i = 0; i < ASCII; i++)
        if (codes[i])
            fprintf(fp, "%d %s\n", i, codes[i]);
    fclose(fp);
}

void *compress_worker(void *arg) {
    ThreadArg *t = arg;
    long size = 0;

    for (long i = t->start; i < t->end; i++)
        size += strlen(t->codes[(unsigned char)t->data[i]]);

    t->out = malloc(size + 1);
    t->out_size = size;

    long pos = 0;
    for (long i = t->start; i < t->end; i++) {
        char *c = t->codes[(unsigned char)t->data[i]];
        strcpy(&t->out[pos], c);
        pos += strlen(c);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        printf("Usage: %s input.txt encoding.txt threads compressed.txt\n", argv[0]);
        return 1;
    }

    char *input = argv[1];
    char *encoding = argv[2];
    int threads = atoi(argv[3]);
    char *output = argv[4];

    FILE *fp = fopen(input, "rb");
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *data = malloc(size);
    fread(data, 1, size, fp);
    fclose(fp);

    unsigned freq[ASCII] = {0};
    for (long i = 0; i < size; i++)
        freq[(unsigned char)data[i]]++;

    Node *root = build_tree(freq);
    char *codes[ASCII] = {0};
    char buf[MAX_CODE];

    gen_codes(root, buf, 0, codes);
    save_codes(codes, encoding);

    pthread_t tid[threads];
    ThreadArg args[threads];

    long chunk = size / threads;
    for (int i = 0; i < threads; i++) {
        args[i].data = data;
        args[i].codes = codes;
        args[i].start = i * chunk;
        args[i].end = (i == threads - 1) ? size : (i + 1) * chunk;
        pthread_create(&tid[i], NULL, compress_worker, &args[i]);
    }

    FILE *out = fopen(output, "w");
    for (int i = 0; i < threads; i++) {
        pthread_join(tid[i], NULL);
        fwrite(args[i].out, 1, args[i].out_size, out);
        free(args[i].out);
    }
    fclose(out);

    printf("Compression completed using %d threads\n", threads);
    return 0;
}


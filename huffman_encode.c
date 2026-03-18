#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ASCII 256
#define MAX_CODE 256

typedef struct Node {
    unsigned char ch;
    unsigned long freq;
    struct Node *left, *right;
} Node;

Node *new_node(unsigned char ch, unsigned long freq) {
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

Node *build_tree(unsigned long freq[]) {
    Node *nodes[ASCII];
    int size = 0;

    for (int i = 0; i < ASCII; i++)
        if (freq[i] > 0)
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

void generate_codes(Node *root, char *code, int depth, char **codes) {
    if (!root) return;

    if (!root->left && !root->right) {
        code[depth] = '\0';
        codes[root->ch] = strdup(code);
        return;
    }

    code[depth] = '0';
    generate_codes(root->left, code, depth + 1, codes);

    code[depth] = '1';
    generate_codes(root->right, code, depth + 1, codes);
}

void read_histogram(char *file, unsigned long freq[]) {
    FILE *fp = fopen(file, "r");
    if (!fp) {
        perror("Histogram file error");
        exit(1);
    }

    char token[64];
    while (fscanf(fp, "%63[^;];", token) == 1) {
        char ch;
        unsigned long count;

        if (token[0] == '\\') {
            int hex;
            sscanf(token, "\\x%x,%lu", &hex, &count);
            ch = (unsigned char)hex;
        } else {
            sscanf(token, "%c,%lu", &ch, &count);
        }
        freq[(unsigned char)ch] = count;
    }

    fclose(fp);
}

void save_codes(char **codes, char *file) {
    FILE *fp = fopen(file, "w");
    if (!fp) {
        perror("Codes file error");
        exit(1);
    }

    for (int i = 0; i < ASCII; i++) {
        if (codes[i]) {
            if (i >= 32 && i <= 126)
                fprintf(fp, "%c %s\n", i, codes[i]);
            else
                fprintf(fp, "\\x%02x %s\n", i, codes[i]);
        }
    }
    fclose(fp);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s hist.txt codes.txt\n", argv[0]);
        return 1;
    }

    unsigned long freq[ASCII] = {0};
    char *codes[ASCII] = {0};
    char buffer[MAX_CODE];

    read_histogram(argv[1], freq);

    Node *root = build_tree(freq);
    generate_codes(root, buffer, 0, codes);

    save_codes(codes, argv[2]);

    printf("Huffman encoding generated (single-threaded)\n");
    return 0;
}

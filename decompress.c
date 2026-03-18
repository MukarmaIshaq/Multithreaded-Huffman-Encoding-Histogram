#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ASCII 256
#define MAX_CODE 256

typedef struct Node {
    unsigned char ch;
    struct Node *left, *right;
} Node;

Node *new_node() {
    Node *n = malloc(sizeof(Node));
    n->left = n->right = NULL;
    return n;
}

void load_codes(char **codes, char *file) {
    FILE *fp = fopen(file, "r");
    int ch;
    char buf[MAX_CODE];
    while (fscanf(fp, "%d %s", &ch, buf) == 2)
        codes[ch] = strdup(buf);
    fclose(fp);
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        printf("Usage: %s compressed.txt encoding.txt threads output.txt\n", argv[0]);
        return 1;
    }

    char *compressed = argv[1];
    char *encoding = argv[2];
    char *output = argv[4];

    char *codes[ASCII] = {0};
    load_codes(codes, encoding);

    Node *root = new_node();
    for (int i = 0; i < ASCII; i++) {
        if (!codes[i]) continue;
        Node *curr = root;
        for (int j = 0; codes[i][j]; j++) {
            if (codes[i][j] == '0') {
                if (!curr->left) curr->left = new_node();
                curr = curr->left;
            } else {
                if (!curr->right) curr->right = new_node();
                curr = curr->right;
            }
        }
        curr->ch = i;
    }

    FILE *in = fopen(compressed, "r");
    FILE *out = fopen(output, "w");

    Node *curr = root;
    int bit;
    while ((bit = fgetc(in)) != EOF) {
        curr = (bit == '0') ? curr->left : curr->right;
        if (!curr->left && !curr->right) {
            fputc(curr->ch, out);
            curr = root;
        }
    }

    fclose(in);
    fclose(out);

    printf("Decompression completed\n");
    return 0;
}


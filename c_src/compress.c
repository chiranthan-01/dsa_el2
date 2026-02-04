#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TREE_HT 256

struct MinHeapNode {
    char data;
    unsigned freq;
    struct MinHeapNode *left, *right;
};

struct MinHeap {
    unsigned size;
    unsigned capacity;
    struct MinHeapNode** array;
};

struct MinHeapNode* newNode(char data, unsigned freq) {
    struct MinHeapNode* temp = (struct MinHeapNode*)malloc(sizeof(struct MinHeapNode));
    temp->left = temp->right = NULL;
    temp->data = data;
    temp->freq = freq;
    return temp;
}

struct MinHeap* createMinHeap(unsigned capacity) {
    struct MinHeap* minHeap = (struct MinHeap*)malloc(sizeof(struct MinHeap));
    minHeap->size = 0;
    minHeap->capacity = capacity;
    minHeap->array = (struct MinHeapNode**)malloc(capacity * sizeof(struct MinHeapNode*));
    return minHeap;
}

void swapMinHeapNode(struct MinHeapNode** a, struct MinHeapNode** b) {
    struct MinHeapNode* t = *a;
    *a = *b;
    *b = t;
}

void minHeapify(struct MinHeap* minHeap, int idx) {
    int smallest = idx;
    int left = 2 * idx + 1;
    int right = 2 * idx + 2;
    if (left < (int)minHeap->size && minHeap->array[left]->freq < minHeap->array[smallest]->freq) smallest = left;
    if (right < (int)minHeap->size && minHeap->array[right]->freq < minHeap->array[smallest]->freq) smallest = right;
    if (smallest != idx) { swapMinHeapNode(&minHeap->array[smallest], &minHeap->array[idx]); minHeapify(minHeap, smallest); }
}

struct MinHeapNode* extractMin(struct MinHeap* minHeap) {
    struct MinHeapNode* temp = minHeap->array[0];
    minHeap->array[0] = minHeap->array[minHeap->size - 1];
    --minHeap->size;
    minHeapify(minHeap, 0);
    return temp;
}

void insertMinHeap(struct MinHeap* minHeap, struct MinHeapNode* node) {
    int i = minHeap->size++;
    while (i && node->freq < minHeap->array[(i - 1) / 2]->freq) {
        minHeap->array[i] = minHeap->array[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    minHeap->array[i] = node;
}

struct MinHeapNode* buildHuffmanTree(char data[], int freq[], int size) {
    struct MinHeapNode *left, *right, *top;
    struct MinHeap* minHeap = createMinHeap(size);
    for (int i = 0; i < size; i++) minHeap->array[i] = newNode(data[i], freq[i]);
    minHeap->size = size;
    for (int i = (size - 1) / 2; i >= 0; i--) minHeapify(minHeap, i);
    while (minHeap->size > 1) {
        left = extractMin(minHeap);
        right = extractMin(minHeap);
        top = newNode('$', left->freq + right->freq);
        top->left = left;
        top->right = right;
        insertMinHeap(minHeap, top);
    }
    return extractMin(minHeap);
}

char codes[256][256];
char path[256];
int top = 0;

void generateCodes(struct MinHeapNode* root) {
    if (root->left) { path[top++] = '0'; generateCodes(root->left); top--; }
    if (root->right) { path[top++] = '1'; generateCodes(root->right); top--; }
    if (!root->left && !root->right) {
        path[top] = '\0';
        strcpy(codes[(unsigned char)root->data], path);
    }
}

unsigned char buffer = 0;
int bit_count = 0;

void writeBit(int bit, FILE* out) {
    if (bit == 1) buffer |= (1 << (7 - bit_count));
    bit_count++;
    if (bit_count == 8) { fwrite(&buffer, 1, 1, out); buffer = 0; bit_count = 0; }
}

void flushBuffer(FILE* out) { if (bit_count > 0) fwrite(&buffer, 1, 1, out); }

int main(int argc, char* argv[]) {
    if (argc != 3) { printf("Usage: compressor <input> <output>\n"); return 1; }

    FILE* in = fopen(argv[1], "rb");
    FILE* out = fopen(argv[2], "wb");
    if (!in || !out) { printf("File Error\n"); return 1; }

    fseek(in, 0, SEEK_END);
    long fileSize = ftell(in);
    rewind(in);

    char* text = (char*)malloc(fileSize);
    fread(text, 1, fileSize, in);

    int freq[256] = {0};
    for (long i = 0; i < fileSize; i++) freq[(unsigned char)text[i]]++;

    char chars[256];
    int f[256];
    int size = 0;
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) { chars[size] = (char)i; f[size] = freq[i]; size++; }
    }

    struct MinHeapNode* root = buildHuffmanTree(chars, f, size);
    generateCodes(root);


    char *filename = argv[1];
    char *cleanName = strrchr(filename, '\\');
    if (!cleanName) cleanName = strrchr(filename, '/');
    if (cleanName) cleanName++; else cleanName = filename;
    
    int nameLen = strlen(cleanName);

    fwrite(&size, sizeof(int), 1, out);
    fwrite(&fileSize, sizeof(long), 1, out);
    fwrite(&nameLen, sizeof(int), 1, out);
    fwrite(cleanName, sizeof(char), nameLen, out);

    for (int i = 0; i < size; i++) {
        unsigned char c = chars[i];
        fwrite(&c, sizeof(unsigned char), 1, out);
        fwrite(&f[i], sizeof(int), 1, out);
    }

    char* code;
    for (long i = 0; i < fileSize; i++) {
        code = codes[(unsigned char)text[i]];
        for (int j = 0; code[j] != '\0'; j++) writeBit(code[j] - '0', out);
    }
    
    flushBuffer(out);
    fclose(in); fclose(out); free(text);
    return 0;
}
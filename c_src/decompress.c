#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct MinHeapNode { char data; unsigned freq; struct MinHeapNode *left, *right; };
struct MinHeap { unsigned size; unsigned capacity; struct MinHeapNode** array; };

struct MinHeapNode* newNode(char data, unsigned freq) {
    struct MinHeapNode* temp = (struct MinHeapNode*)malloc(sizeof(struct MinHeapNode));
    temp->left = temp->right = NULL; temp->data = data; temp->freq = freq; return temp;
}
struct MinHeap* createMinHeap(unsigned capacity) {
    struct MinHeap* minHeap = (struct MinHeap*)malloc(sizeof(struct MinHeap));
    minHeap->size = 0; minHeap->capacity = capacity;
    minHeap->array = (struct MinHeapNode**)malloc(capacity * sizeof(struct MinHeapNode*)); return minHeap;
}
void swapMinHeapNode(struct MinHeapNode** a, struct MinHeapNode** b) { struct MinHeapNode* t = *a; *a = *b; *b = t; }
void minHeapify(struct MinHeap* minHeap, int idx) {
    int smallest = idx, left = 2 * idx + 1, right = 2 * idx + 2;
    if (left < (int)minHeap->size && minHeap->array[left]->freq < minHeap->array[smallest]->freq) smallest = left;
    if (right < (int)minHeap->size && minHeap->array[right]->freq < minHeap->array[smallest]->freq) smallest = right;
    if (smallest != idx) { swapMinHeapNode(&minHeap->array[smallest], &minHeap->array[idx]); minHeapify(minHeap, smallest); }
}
struct MinHeapNode* extractMin(struct MinHeap* minHeap) {
    struct MinHeapNode* temp = minHeap->array[0];
    minHeap->array[0] = minHeap->array[minHeap->size - 1]; --minHeap->size; minHeapify(minHeap, 0); return temp;
}
void insertMinHeap(struct MinHeap* minHeap, struct MinHeapNode* node) {
    int i = minHeap->size++;
    while (i && node->freq < minHeap->array[(i - 1) / 2]->freq) { minHeap->array[i] = minHeap->array[(i - 1) / 2]; i = (i - 1) / 2; }
    minHeap->array[i] = node;
}
struct MinHeapNode* buildHuffmanTree(char data[], int freq[], int size) {
    struct MinHeapNode *left, *right, *top; struct MinHeap* minHeap = createMinHeap(size);
    for (int i = 0; i < size; i++) minHeap->array[i] = newNode(data[i], freq[i]);
    minHeap->size = size;
    for (int i = (size - 1) / 2; i >= 0; i--) minHeapify(minHeap, i);
    while (minHeap->size > 1) {
        left = extractMin(minHeap); right = extractMin(minHeap);
        top = newNode('$', left->freq + right->freq); top->left = left; top->right = right; insertMinHeap(minHeap, top);
    }
    return extractMin(minHeap);
}

int main(int argc, char* argv[]) {
    if (argc != 2) return 1;
    FILE* in = fopen(argv[1], "rb");
    if (!in) return 1;

    int size, nameLen;
    long totalChars;
    fread(&size, sizeof(int), 1, in);
    fread(&totalChars, sizeof(long), 1, in);
    fread(&nameLen, sizeof(int), 1, in);

    char originalName[256];
    fread(originalName, sizeof(char), nameLen, in);
    originalName[nameLen] = '\0';

   
    char outputPath[512];
    char *lastSlash = strrchr(argv[1], '\\');
    if (!lastSlash) lastSlash = strrchr(argv[1], '/');

    if (lastSlash) {
        int dirLen = lastSlash - argv[1] + 1;
        strncpy(outputPath, argv[1], dirLen); outputPath[dirLen] = '\0';
        strcat(outputPath, "restored_"); strcat(outputPath, originalName);
    } else {
        sprintf(outputPath, "restored_%s", originalName);
    }

    FILE* out = fopen(outputPath, "wb");
    char chars[256]; int freq[256];
    for (int i = 0; i < size; i++) {
        unsigned char c; fread(&c, sizeof(unsigned char), 1, in); chars[i] = (char)c;
        fread(&freq[i], sizeof(int), 1, in);
    }

    struct MinHeapNode* root = buildHuffmanTree(chars, freq, size);
    struct MinHeapNode* curr = root;
    unsigned char buffer;
    long decodedCount = 0;

    while (fread(&buffer, 1, 1, in) && decodedCount < totalChars) {
        for (int i = 7; i >= 0; i--) {
            int bit = (buffer >> i) & 1;
            if (bit == 0) curr = curr->left; else curr = curr->right;
            if (!curr->left && !curr->right) {
                fputc(curr->data, out); decodedCount++; curr = root;
                if (decodedCount == totalChars) break;
            }
        }
    }
    fclose(in); fclose(out);
    printf("%s", outputPath); // Return path to Python
    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BLOCK_SIZE 16

// Generate random bytes
void random_bytes(unsigned char *buf, size_t len) {
    if (1 != RAND_bytes(buf, len)) {
        fprintf(stderr, "RAND_bytes failed\n");
        exit(EXIT_FAILURE);
    }
}

// Encryption oracle: prepends/appends 5–10 random bytes, then
// encrypts under a random key in ECB or CBC mode (half chance each).
// Returns ciphertext (malloc'd), sets *mode=1 for ECB, 0 for CBC, and *out_len.
unsigned char* encryption_oracle(const unsigned char *input, size_t in_len,
                                 int *mode, size_t *out_len) {
    unsigned char key[BLOCK_SIZE];
    random_bytes(key, BLOCK_SIZE);

    int pre = 5 + rand() % 6;
    int suf = 5 + rand() % 6;
    size_t total_len = pre + in_len + suf;

    unsigned char *buf = malloc(total_len);
    if (!buf) { perror("malloc"); exit(EXIT_FAILURE); }
    random_bytes(buf, pre);
    memcpy(buf + pre, input, in_len);
    random_bytes(buf + pre + in_len, suf);

    // Prepare EVP context
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) { fprintf(stderr, "EVP_CIPHER_CTX_new failed\n"); exit(EXIT_FAILURE); }

    // Randomly choose mode: 1=ECB, 0=CBC
    *mode = rand() % 2;
    if (*mode == 1) {
        // ECB
        EVP_EncryptInit_ex(ctx, EVP_aes_128_ecb(), NULL, key, NULL);
        EVP_CIPHER_CTX_set_padding(ctx, 1);
    } else {
        // CBC
        unsigned char iv[BLOCK_SIZE];
        random_bytes(iv, BLOCK_SIZE);
        EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, key, iv);
        EVP_CIPHER_CTX_set_padding(ctx, 1);
    }

    // Ciphertext buffer: allow extra block for padding
    size_t max_ct_len = ((total_len + BLOCK_SIZE - 1) / BLOCK_SIZE) * BLOCK_SIZE + BLOCK_SIZE;
    unsigned char *cipher = malloc(max_ct_len);
    if (!cipher) { perror("malloc"); exit(EXIT_FAILURE); }

    int len1 = 0, len2 = 0;
    if (1 != EVP_EncryptUpdate(ctx, cipher, &len1, buf, total_len)) {
        fprintf(stderr, "EncryptUpdate failed\n"); exit(EXIT_FAILURE);
    }
    if (1 != EVP_EncryptFinal_ex(ctx, cipher + len1, &len2)) {
        fprintf(stderr, "EncryptFinal_ex failed\n"); exit(EXIT_FAILURE);
    }
    *out_len = len1 + len2;

    EVP_CIPHER_CTX_free(ctx);
    free(buf);
    return cipher;
}

// Detect mode by checking for repeated 16-byte blocks
int detect_ecb(const unsigned char *cipher, size_t len) {
    int blocks = len / BLOCK_SIZE;
    for (int i = 0; i < blocks; i++) {
        for (int j = i + 1; j < blocks; j++) {
            if (memcmp(cipher + i*BLOCK_SIZE, cipher + j*BLOCK_SIZE, BLOCK_SIZE) == 0)
                return 1; // ECB
        }
    }
    return 0; // CBC
}

int main(void) {
    srand((unsigned)time(NULL));

    size_t correct = 0, trials = 100;
    unsigned char input[64];
    memset(input, 'A', sizeof(input));

    for (size_t i = 0; i < trials; i++) {
        int real_mode;
        size_t ct_len;
        unsigned char *ct = encryption_oracle(input, sizeof(input), &real_mode, &ct_len);
        int guess_ecb = detect_ecb(ct, ct_len);
        if (guess_ecb == real_mode) correct++;
        free(ct);
    }

    printf("Detection accuracy: %.2f%%\n", 100.0 * correct / trials);
    return 0;
}

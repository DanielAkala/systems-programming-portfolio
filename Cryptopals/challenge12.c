#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <ctype.h>

#define BLOCK_SIZE 16

static unsigned char GLOBAL_KEY[BLOCK_SIZE];
static int key_initialized = 0;
static unsigned char *UNKNOWN = NULL;
static size_t UNKNOWN_LEN = 0;

// Base64 lookup
static int b64_value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

// Decode Base64 string to raw bytes, returns malloc'd buffer
unsigned char* base64_decode(const char *in, size_t in_len, size_t *out_len) {
    size_t alloc = in_len * 3 / 4;
    unsigned char *out = malloc(alloc);
    unsigned char buf[4]; int buf_i = 0;
    size_t out_i = 0;
    for (size_t i = 0; i < in_len; i++) {
        char c = in[i];
        if (isspace((unsigned char)c)) continue;
        if (c == '=') { buf[buf_i++] = 0; }
        else {
            int v = b64_value(c);
            if (v < 0) continue;
            buf[buf_i++] = (unsigned char)v;
        }
        if (buf_i == 4) {
            out[out_i++] = (buf[0] << 2) | (buf[1] >> 4);
            out[out_i++] = ((buf[1] & 0x0F) << 4) | (buf[2] >> 2);
            out[out_i++] = ((buf[2] & 0x03) << 6) | buf[3];
            buf_i = 0;
        }
    }
    if (in_len >= 1 && in[in_len-1] == '=') out_i--;
    if (in_len >= 2 && in[in_len-2] == '=') out_i--;
    *out_len = out_i;
    return out;
}

// Initialize key and unknown string
void init_oracle() {
    if (key_initialized) return;
    RAND_bytes(GLOBAL_KEY, BLOCK_SIZE);
    const char *unknown_b64 =
        "Um9sbGluJyBpbiBteSA1LjAKV2l0aCBteSByYWct" \
        "dG9wIGRvd24gc28gbXkgaGFpciBjYW4gYmxvdwpU" \
        "aGUgZ2lybGllcyBvbiBzdGFuZGJ5IHdhdmluZyBqdX" \
        "N0IHRvIHNheSBoaQpEaWQgeW91IHN0b3A/IE5vLCBJ" \
        "IGp1c3QgZHJvdmUgYnkK";
    size_t b64_len = strlen(unknown_b64);
    UNKNOWN = base64_decode(unknown_b64, b64_len, &UNKNOWN_LEN);
    key_initialized = 1;
}

// Oracle: prepend nothing, append UNKNOWN, encrypt under AES-128-ECB
unsigned char* encryption_oracle(const unsigned char *input, size_t in_len, size_t *out_len) {
    init_oracle();
    size_t total = in_len + UNKNOWN_LEN;
    size_t padded = ((total + BLOCK_SIZE -1)/BLOCK_SIZE)*BLOCK_SIZE;
    unsigned char *buf = malloc(padded);
    memcpy(buf, input, in_len);
    memcpy(buf + in_len, UNKNOWN, UNKNOWN_LEN);
    unsigned char pad = padded - total;
    memset(buf + total, pad, pad);

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    EVP_EncryptInit_ex(ctx, EVP_aes_128_ecb(), NULL, GLOBAL_KEY, NULL);
    EVP_CIPHER_CTX_set_padding(ctx, 0);

    unsigned char *ct = malloc(padded);
    int len1 = 0, len2 = 0;
    EVP_EncryptUpdate(ctx, ct, &len1, buf, padded);
    EVP_EncryptFinal_ex(ctx, ct + len1, &len2);
    EVP_CIPHER_CTX_free(ctx);
    free(buf);

    *out_len = len1 + len2;
    return ct;
}

// Detect block size
size_t detect_block_size() {
    size_t prev = 0;
    for (size_t i = 1; i < 64; i++) {
        size_t ct_len;
        unsigned char *ct = encryption_oracle((unsigned char*)"", i, &ct_len);
        free(ct);
        if (prev && ct_len > prev)
            return ct_len - prev;
        prev = ct_len;
    }
    return 0;
}

// Detect ECB by duplicate blocks
int is_ecb(size_t block_size) {
    unsigned char *inp = malloc(block_size*4);
    memset(inp, 'A', block_size*4);
    size_t ct_len;
    unsigned char *ct = encryption_oracle(inp, block_size*4, &ct_len);
    free(inp);
    int blocks = ct_len / block_size;
    for (int i = 0; i < blocks; i++)
        for (int j = i+1; j < blocks; j++)
            if (!memcmp(ct+i*block_size, ct+j*block_size, block_size)) {
                free(ct);
                return 1;
            }
    free(ct);
    return 0;
}

int main(void) {
    size_t block_size = detect_block_size();
    printf("Detected block size: %zu\n", block_size);
    if (!is_ecb(block_size)) {
        fprintf(stderr, "Not ECB mode!\n");
        return 1;
    }
    printf("ECB mode confirmed\n");

    // Byte-at-a-time decryption
    size_t unknown_len = ((UNKNOWN_LEN + block_size -1)/block_size)*block_size;
    unsigned char *recovered = malloc(unknown_len+1);
    size_t rec_len = 0;

    for (size_t idx = 0; idx < UNKNOWN_LEN; idx++) {
        size_t prefix = block_size - (idx % block_size) - 1;
        unsigned char *inp = malloc(prefix);
        memset(inp, 'A', prefix);

        size_t ct_len;
        unsigned char *ct = encryption_oracle(inp, prefix, &ct_len);
        size_t target_block = idx / block_size;

        unsigned char *dict = malloc(256 * block_size);
        for (int b = 0; b < 256; b++) {
            unsigned char *probe = malloc(prefix + rec_len + 1);
            memset(probe, 'A', prefix);
            memcpy(probe+prefix, recovered, rec_len);
            probe[prefix+rec_len] = (unsigned char)b;
            size_t ct2_len;
            unsigned char *ct2 = encryption_oracle(probe, prefix+rec_len+1, &ct2_len);
            memcpy(dict + b*block_size, ct2 + target_block*block_size, block_size);
            free(probe);
            free(ct2);
        }

        unsigned char *blk = ct + target_block*block_size;
        int found = 0;
        for (int b = 0; b < 256; b++) {
            if (!memcmp(blk, dict + b*block_size, block_size)) {
                recovered[rec_len++] = (unsigned char)b;
                found = 1;
                break;
            }
        }
        free(dict);
        free(inp);
        free(ct);
        if (!found) break;
    }
    recovered[rec_len] = '\0';
    printf("Recovered plaintext: %s\n", recovered);
    free(recovered);
    free(UNKNOWN);
    return 0;
}

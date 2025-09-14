#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Compute Hamming distance (number of differing bits)
int hamming_distance(const unsigned char *a, const unsigned char *b, size_t len) {
    int dist = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char x = a[i] ^ b[i];
        while (x) {
            dist += x & 1;
            x >>= 1;
        }
    }
    return dist;
}

// Base64 value lookup
static int b64_value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

// Decode a Base64 string to raw bytes
unsigned char* base64_decode(const char* in, size_t in_len, size_t* out_len) {
    size_t alloc = in_len * 3 / 4;
    unsigned char* out = malloc(alloc);
    unsigned char buf[4];
    int buf_i = 0;
    size_t out_i = 0;
    for (size_t i = 0; i < in_len; i++) {
        char c = in[i];
        if (isspace((unsigned char)c)) continue;
        if (c == '=') {
            buf[buf_i++] = 0;
        } else {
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
    // Adjust for padding
    if (in_len >= 1 && in[in_len - 1] == '=') out_i--;
    if (in_len >= 2 && in[in_len - 2] == '=') out_i--;
    *out_len = out_i;
    return out;
}

// Score text by English letter frequency
static double score_text(const unsigned char* data, size_t len) {
    static const double freq[27] = {
        8.167,1.492,2.782,4.253,12.702,2.228,2.015,6.094,
        6.966,0.153,0.772,4.025,2.406,6.749,7.507,1.929,
        0.095,5.987,6.327,9.056,2.758,0.978,2.360,0.150,
        1.974,0.074, 13.000 /* space */
    };
    double score = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = data[i];
        if (c >= 'a' && c <= 'z')       score += freq[c - 'a'];
        else if (c >= 'A' && c <= 'Z')  score += freq[c - 'A'];
        else if (c == ' ')              score += freq[26];
        else if (isprint(c))            score += 0;
        else                            score -= 20;
    }
    return score;
}

// Structure to hold keysize and its normalized distance
typedef struct { int keysize; double norm; } keydist;

int compare_keydist(const void *a, const void *b) {
    double da = ((keydist*)a)->norm;
    double db = ((keydist*)b)->norm;
    return (da < db) ? -1 : (da > db) ? 1 : 0;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <base64-file>\n", argv[0]);
        return EXIT_FAILURE;
    }
    // Read Base64 file
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("fopen"); return EXIT_FAILURE; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b64 = malloc(sz + 1);
    fread(b64, 1, sz, f);
    b64[sz] = '\0';
    fclose(f);

    // Decode to raw ciphertext
    size_t ct_len;
    unsigned char *cipher = base64_decode(b64, sz, &ct_len);
    free(b64);

    // Compute normalized Hamming distances for keysizes 2..40
    int MIN_K = 2, MAX_K = 40;
    int num_keys = MAX_K - MIN_K + 1;
    keydist *kd = malloc(num_keys * sizeof(keydist));
    for (int ks = MIN_K; ks <= MAX_K; ks++) {
        int idx = ks - MIN_K;
        kd[idx].keysize = ks;
        int blocks = 4;
        if ((size_t)ks * blocks > ct_len) blocks = ct_len / ks;
        double total = 0;
        for (int i = 0; i < blocks - 1; i++) {
            total += (double)hamming_distance(
                cipher + i*ks,
                cipher + (i+1)*ks,
                ks
            ) / ks;
        }
        kd[idx].norm = total / (blocks - 1);
    }
    qsort(kd, num_keys, sizeof(keydist), compare_keydist);

    // Try top 3 candidate keysizes
    double best_score = -1e9;
    char *best_key = NULL;
    char *best_plain = NULL;
    int CAND = 3;

    for (int c = 0; c < CAND; c++) {
        int ks = kd[c].keysize;
        char *key = malloc(ks + 1);
        // Recover each key byte
        for (int i = 0; i < ks; i++) {
            size_t n = (ct_len + ks - 1 - i) / ks;
            unsigned char *block = malloc(n);
            for (size_t j = 0, pos = i; pos < ct_len; j++, pos += ks) {
                block[j] = cipher[pos];
            }
            double best_sub = -1e9;
            unsigned char best_b = 0;
            for (int b = 0; b < 256; b++) {
                unsigned char *plain = malloc(n);
                for (size_t x = 0; x < n; x++) plain[x] = block[x] ^ (unsigned char)b;
                double s = score_text(plain, n);
                free(plain);
                if (s > best_sub) { best_sub = s; best_b = b; }
            }
            key[i] = best_b;
            free(block);
        }
        key[ks] = '\0';

        // Decrypt full ciphertext
        char *plain = malloc(ct_len + 1);
        for (size_t i = 0; i < ct_len; i++) {
            plain[i] = cipher[i] ^ key[i % ks];
        }
        plain[ct_len] = '\0';

        double fs = score_text((unsigned char*)plain, ct_len);
        if (fs > best_score) {
            best_score = fs;
            free(best_key);
            free(best_plain);
            best_key = key;
            best_plain = plain;
        } else {
            free(key);
            free(plain);
        }
    }

    // Print the winning key and plaintext
    printf("Best key: %s\n", best_key);
    printf("Plaintext:\n%s\n", best_plain);

    // Cleanup
    free(cipher);
    free(kd);
    free(best_key);
    free(best_plain);
    return EXIT_SUCCESS;
}

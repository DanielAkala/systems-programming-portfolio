#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <openssl/evp.h>

// Base64 lookup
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
    if (!out) { perror("malloc"); exit(EXIT_FAILURE); }
    unsigned char buf[4]; int buf_i = 0;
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
    // adjust for padding
    if (in_len >= 1 && in[in_len-1] == '=') out_i--;
    if (in_len >= 2 && in[in_len-2] == '=') out_i--;
    *out_len = out_i;
    return out;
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
    if (!b64) { perror("malloc"); return EXIT_FAILURE; }
    fread(b64, 1, sz, f);
    b64[sz] = '\0';
    fclose(f);

    // Decode Base64 to ciphertext
    size_t ct_len;
    unsigned char *cipher = base64_decode(b64, sz, &ct_len);
    free(b64);

    // Prepare EVP context for AES-128-ECB decryption
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) { fprintf(stderr, "EVP_CIPHER_CTX_new failed\n"); return EXIT_FAILURE; }
    const unsigned char key[16] = "YELLOW SUBMARINE";
    if (1 != EVP_DecryptInit_ex(ctx, EVP_aes_128_ecb(), NULL, key, NULL)) {
        fprintf(stderr, "EVP_DecryptInit_ex failed\n"); return EXIT_FAILURE; }
    EVP_CIPHER_CTX_set_padding(ctx, 0);

    // ECB decrypt entire ciphertext
    unsigned char *ecb_plain = malloc(ct_len);
    int len1 = 0, len2 = 0;
    if (1 != EVP_DecryptUpdate(ctx, ecb_plain, &len1, cipher, ct_len)) {
        fprintf(stderr, "EVP_DecryptUpdate failed\n"); return EXIT_FAILURE; }
    if (1 != EVP_DecryptFinal_ex(ctx, ecb_plain + len1, &len2)) {
        fprintf(stderr, "EVP_DecryptFinal_ex failed\n"); return EXIT_FAILURE; }
    EVP_CIPHER_CTX_free(ctx);

    int total_plain_len = len1 + len2;
    if ((size_t)total_plain_len != ct_len) {
        fprintf(stderr, "Unexpected ECB decrypt length %d (expected %zu)\n",
                total_plain_len, ct_len);
    }

    // Perform CBC unpadding: xor with previous cipher (IV is zero)
    unsigned char iv[16] = {0};
    unsigned char *plain = malloc(ct_len + 1);
    for (size_t i = 0; i < ct_len; i += 16) {
        for (int j = 0; j < 16; j++) {
            plain[i + j] = ecb_plain[i + j] ^ iv[j];
        }
        memcpy(iv, cipher + i, 16);
    }
    plain[ct_len] = '\0';

    // Print plaintext
    printf("%s", plain);

    // Cleanup
    free(cipher);
    free(ecb_plain);
    free(plain);
    return EXIT_SUCCESS;
}

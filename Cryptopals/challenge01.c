#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Convert a hex character to its integer value
static int hex_value(char c) {
    if ('0' <= c && c <= '9') return c - '0';
    if ('a' <= c && c <= 'f') return c - 'a' + 10;
    if ('A' <= c && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Decode a hex string into bytes
unsigned char* hex_to_bytes(const char* hex, size_t* out_len) {
    size_t len = strlen(hex);
    if (len % 2 != 0) {
        fprintf(stderr, "Hex string must have even length" "\n");
        exit(EXIT_FAILURE);
    }
    *out_len = len / 2;
    unsigned char* buf = malloc(*out_len);
    if (!buf) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < *out_len; i++) {
        int hi = hex_value(hex[2 * i]);
        int lo = hex_value(hex[2 * i + 1]);
        if (hi < 0 || lo < 0) {
            fprintf(stderr, "Invalid hex character '%c%c'\n", hex[2*i], hex[2*i+1]);
            free(buf);
            exit(EXIT_FAILURE);
        }
        buf[i] = (hi << 4) | lo;
    }
    return buf;
}

// Encode bytes into Base64
char* base64_encode(const unsigned char* data, size_t len) {
    static const char* b64_table =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";
    size_t out_len = 4 * ((len + 2) / 3);
    char* out = malloc(out_len + 1);
    if (!out) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    char* p = out;
    for (size_t i = 0; i < len; i += 3) {
        int remaining = len - i;
        unsigned b0 = data[i];
        unsigned b1 = (remaining > 1) ? data[i+1] : 0;
        unsigned b2 = (remaining > 2) ? data[i+2] : 0;

        // 4 sextets
        unsigned s0 = (b0 >> 2) & 0x3F;
        unsigned s1 = ((b0 & 0x03) << 4) | ((b1 >> 4) & 0x0F);
        unsigned s2 = ((b1 & 0x0F) << 2) | ((b2 >> 6) & 0x03);
        unsigned s3 = b2 & 0x3F;

        *p++ = b64_table[s0];
        *p++ = b64_table[s1];
        *p++ = (remaining > 1) ? b64_table[s2] : '=';
        *p++ = (remaining > 2) ? b64_table[s3] : '=';
    }
    *p = '\0';
    return out;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <hex-string>\n", argv[0]);
        return EXIT_FAILURE;
    }

    size_t bytes_len;
    unsigned char *bytes = hex_to_bytes(argv[1], &bytes_len);
    char *b64 = base64_encode(bytes, bytes_len);

    puts(b64);

    free(bytes);
    free(b64);
    return EXIT_SUCCESS;
}
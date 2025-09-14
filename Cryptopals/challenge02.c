#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Convert a single hex digit to its integer value (0-15)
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
        fprintf(stderr, "Hex string must have even length\n");
        exit(EXIT_FAILURE);
    }
    *out_len = len / 2;
    unsigned char* buf = malloc(*out_len);
    if (!buf) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < *out_len; i++) {
        int hi = hex_value(hex[2*i]);
        int lo = hex_value(hex[2*i+1]);
        if (hi < 0 || lo < 0) {
            fprintf(stderr, "Invalid hex char '%c%c'\n", hex[2*i], hex[2*i+1]);
            free(buf);
            exit(EXIT_FAILURE);
        }
        buf[i] = (hi << 4) | lo;
    }
    return buf;
}

// Encode bytes into a lowercase hex string
char *bytes_to_hex(const unsigned char *data, size_t len) {
    char *out = malloc(len * 2 + 1);
    if (!out) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    char *p = out;
    for (size_t i = 0; i < len; i++) {
        sprintf(p, "%02x", data[i]);
        p += 2;
    }
    *p = '\0';
    return out;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <hex1> <hex2>\n", argv[0]);
        return EXIT_FAILURE;
    }

    size_t len1, len2;
    unsigned char *b1 = hex_to_bytes(argv[1], &len1);
    unsigned char *b2 = hex_to_bytes(argv[2], &len2);

    if (len1 != len2) {
        fprintf(stderr, "Error: inputs must be equal-length\n");
        return EXIT_FAILURE;
    }

    unsigned char *out = malloc(len1);
    if (!out) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < len1; i++) {
        out[i] = b1[i] ^ b2[i];
    }

    char *hex_out = bytes_to_hex(out, len1);
    puts(hex_out);

    free(b1);
    free(b2);
    free(out);
    free(hex_out);
    return EXIT_SUCCESS;
}

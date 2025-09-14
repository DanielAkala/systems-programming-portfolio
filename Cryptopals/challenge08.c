#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Convert a single hex digit to its integer value
static int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Decode a hex string into bytes; caller must free the returned buffer
unsigned char* hex_to_bytes(const char* hex, size_t* out_len) {
    size_t len = strlen(hex);
    if (len % 2 != 0) {
        fprintf(stderr, "Hex string must have even length: %s\n", hex);
        exit(EXIT_FAILURE);
    }
    *out_len = len / 2;
    unsigned char* buf = malloc(*out_len);
    if (!buf) { perror("malloc"); exit(EXIT_FAILURE); }
    for (size_t i = 0; i < *out_len; i++) {
        int hi = hex_value(hex[2*i]);
        int lo = hex_value(hex[2*i+1]);
        if (hi < 0 || lo < 0) {
            fprintf(stderr, "Invalid hex chars '%c%c'\n", hex[2*i], hex[2*i+1]);
            free(buf);
            exit(EXIT_FAILURE);
        }
        buf[i] = (hi << 4) | lo;
    }
    return buf;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <hex-file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *f = fopen(argv[1], "r");
    if (!f) { perror("fopen"); return EXIT_FAILURE; }

    char line[1024];
    int best_line = 0;
    int max_repeats = 0;
    int lineno = 0;
    char *best_cipher = NULL;

    while (fgets(line, sizeof(line), f)) {
        lineno++;
        // strip newline
        size_t hexlen = strcspn(line, "\r\n");
        line[hexlen] = '\0';
        if (hexlen == 0) continue;

        size_t buf_len;
        unsigned char *buf = hex_to_bytes(line, &buf_len);
        size_t blocks = buf_len / 16;
        int repeats = 0;

        // count duplicates
        for (size_t i = 0; i < blocks; i++) {
            for (size_t j = i+1; j < blocks; j++) {
                if (memcmp(buf + i*16, buf + j*16, 16) == 0) {
                    repeats++;
                }
            }
        }

        if (repeats > max_repeats) {
            max_repeats = repeats;
            best_line = lineno;
            free(best_cipher);
            best_cipher = strdup(line);
        }
        free(buf);
    }
    fclose(f);

    if (best_cipher) {
        printf("Detected ECB on line %d with %d repeated blocks:\n", best_line, max_repeats);
        printf("%s\n", best_cipher);
        free(best_cipher);
    } else {
        printf("No ECB encrypted line detected.\n");
    }

    return EXIT_SUCCESS;
}

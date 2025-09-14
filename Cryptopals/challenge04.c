#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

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
            fprintf(stderr, "Invalid hex char '%c%c'\n", hex[2*i], hex[2*i+1]);
            free(buf);
            exit(EXIT_FAILURE);
        }
        buf[i] = (hi << 4) | lo;
    }
    return buf;
}

// Score a text buffer based on English letter frequency
static double score_text(const unsigned char* data, size_t len) {
    static const double freq[27] = {
        8.167, 1.492, 2.782, 4.253,12.702, 2.228, 2.015, 6.094,
        6.966, 0.153, 0.772, 4.025, 2.406, 6.749, 7.507, 1.929,
        0.095, 5.987, 6.327, 9.056, 2.758, 0.978, 2.360, 0.150,
        1.974, 0.074, /* a-z then space */ 13.000
    };
    double score = 0.0;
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

// XOR a buffer with a single byte key
unsigned char* single_byte_xor(const unsigned char* in, size_t len, unsigned char key) {
    unsigned char* out = malloc(len + 1);
    if (!out) { perror("malloc"); exit(EXIT_FAILURE); }
    for (size_t i = 0; i < len; i++) {
        out[i] = in[i] ^ key;
    }
    out[len] = '\0';
    return out;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *f = fopen(argv[1], "r");
    if (!f) { perror("fopen"); return EXIT_FAILURE; }

    char line[1024];
    int best_line = 0;
    unsigned char best_key = 0;
    unsigned char *best_plain = NULL;
    double best_score = -1e9;
    int lineno = 0;

    while (fgets(line, sizeof(line), f)) {
        lineno++;
        // Trim newline
        size_t hexlen = strcspn(line, "\r\n");
        line[hexlen] = '\0';
        if (hexlen == 0) continue;

        size_t datalen;
        unsigned char *data = hex_to_bytes(line, &datalen);

        // Find best key for this line
        double local_best = -1e9;
        unsigned char local_key = 0;
        unsigned char *local_plain = NULL;

        for (int k = 0; k < 256; k++) {
            unsigned char key = (unsigned char)k;
            unsigned char *plain = single_byte_xor(data, datalen, key);
            double s = score_text(plain, datalen);
            if (s > local_best) {
                local_best = s;
                local_key = key;
                free(local_plain);
                local_plain = plain;
            } else {
                free(plain);
            }
        }

        // Compare to global best
        if (local_best > best_score) {
            best_score = local_best;
            best_key = local_key;
            best_line = lineno;
            free(best_plain);
            best_plain = local_plain;
        } else {
            free(local_plain);
        }

        free(data);
    }

    fclose(f);

    if (best_plain) {
        printf("Line %d: Key=0x%02x ('%c')\n", best_line, best_key,
               isprint(best_key) ? best_key : '?');
        printf("Plaintext: %s\n", best_plain);
        free(best_plain);
    } else {
        printf("No single-byte XOR detected.\n");
    }
    return EXIT_SUCCESS;
}

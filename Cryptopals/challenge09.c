#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// PKCS#7 pad `data` of length `len` to a multiple of `block_size`.
// Returns a newly malloc'd buffer, with length written to `out_len`.
unsigned char* pkcs7_pad(const unsigned char* data, size_t len,
                        size_t block_size, size_t* out_len) {
    if (block_size == 0 || block_size > 255) {
        fprintf(stderr, "Invalid block size %zu\n", block_size);
        exit(EXIT_FAILURE);
    }
    size_t pad_len = block_size - (len % block_size);
    if (pad_len == 0) pad_len = block_size;
    *out_len = len + pad_len;
    unsigned char* out = malloc(*out_len);
    if (!out) { perror("malloc"); exit(EXIT_FAILURE); }
    memcpy(out, data, len);
    // Fill padding bytes with value of pad_len
    memset(out + len, (unsigned char)pad_len, pad_len);
    return out;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <blocksize> <string>\n", argv[0]);
        fprintf(stderr, "Example: %s 20 'YELLOW SUBMARINE'\n", argv[0]);
        return EXIT_FAILURE;
    }
    size_t block_size = (size_t)atoi(argv[1]);
    const char* input = argv[2];
    size_t input_len = strlen(input);

    size_t out_len;
    unsigned char* padded = pkcs7_pad((const unsigned char*)input,
                                      input_len,
                                      block_size,
                                      &out_len);

    // Print result: ASCII chars for printable, else \xHH
    for (size_t i = 0; i < out_len; i++) {
        unsigned char c = padded[i];
        if (isprint(c)) {
            putchar(c);
        } else {
            printf("\\x%02x", c);
        }
    }
    putchar('\n');

    free(padded);
    return EXIT_SUCCESS;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    // The plaintext to encrypt
    const char *plaintext =
        "Burning 'em, if you ain't quick and nimble\n"
        "I go crazy when I hear a cymbal";
    const char *key = "ICE";

    size_t pt_len = strlen(plaintext);
    size_t key_len = strlen(key);
    unsigned char *cipher = malloc(pt_len);
    if (!cipher) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    // Repeating-key XOR
    for (size_t i = 0; i < pt_len; i++) {
        cipher[i] = plaintext[i] ^ key[i % key_len];
    }

    // Print as hex
    for (size_t i = 0; i < pt_len; i++) {
        printf("%02x", cipher[i]);
    }
    printf("\n");

    free(cipher);
    return EXIT_SUCCESS;
}
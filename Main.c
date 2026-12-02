#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "legv8_decoder.h"

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <program.bin>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "rb");
    if (file == NULL) {
        fprintf(stderr, "Could not open %s\n", argv[1]);
        return 1;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return 1;
    }

    long file_size = ftell(file);
    if (file_size < 0 || file_size % 4 != 0) {
        fclose(file);
        return 1;
    }

    size_t length = (size_t)file_size / 4;
    uint32_t *instructions = malloc(length * sizeof(*instructions));
    unsigned char *bytes = malloc(length * 4);
    if (instructions == NULL || bytes == NULL) {
        free(instructions);
        free(bytes);
        fclose(file);
        return 1;
    }

    rewind(file);
    if (fread(bytes, 4, length, file) != length) {
        fprintf(stderr, "Failed to read %s\n", argv[1]);
        free(bytes);
        free(instructions);
        fclose(file);
        return 1;
    }
    fclose(file);

    for (size_t i = 0; i < length; ++i) {
        instructions[i] = ((uint32_t)bytes[i * 4] << 24)
                        | ((uint32_t)bytes[i * 4 + 1] << 16)
                        | ((uint32_t)bytes[i * 4 + 2] << 8)
                        | (uint32_t)bytes[i * 4 + 3];
    }
    free(bytes);

    unsigned char *labels = calloc(length, 1);
    if (labels == NULL) {
        free(instructions);
        return 1;
    }

    for (size_t pc = 0; pc < length; ++pc) {
        int64_t immediate = decode_branch(instructions[pc]);
        if (immediate == INT64_MIN)
            continue;

        int64_t target = (int64_t)(pc * 4) + immediate;
        if (target < 0 || target >= (int64_t)(length * 4) || (target & 3) != 0)
            continue;

        labels[(size_t)target / 4] = 1;
    }

    for (size_t pc = 0; pc < length; ++pc) {
        if (labels[pc])
            printf("L%zu:\n", pc);

        DecodedInstruction decoded = decode(instructions[pc]);
        print_instruction(&decoded, pc);
    }

    free(labels);
    free(instructions);
    return 0;
}

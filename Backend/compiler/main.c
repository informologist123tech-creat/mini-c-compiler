#include <stdio.h>
#include <stdlib.h>
#include "parser.h"
#include "symtab.h"
#include "codegen.h"
#include "error.h"

/* Read a whole file into a string (must be freed by the caller). */
static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    long size;
    char *buffer;

    if (f == NULL)
        fatal(0, "cannot open '%s'", path);

    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);

    buffer = malloc(size + 1);
    if (buffer == NULL)
        fatal(0, "out of memory");
    buffer[fread(buffer, 1, size, f)] = '\0';
    fclose(f);
    return buffer;
}

int main(int argc, char *argv[])
{
    const char *input_path;
    const char *output_path = "output.asm";
    char *source;
    Node *program;
    FILE *out;

    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s input.c [output.asm]\n", argv[0]);
        return 1;
    }
    input_path = argv[1];
    if (argc == 3)
        output_path = argv[2];

    source = read_file(input_path);

    /* 1. lexer + parser: source text -> syntax tree */
    program = parse_program(source);

    /* 2. symbol table + semantic checks */
    check_program(program);

    /* 3. code generator: syntax tree -> assembly */
    out = fopen(output_path, "w");
    if (out == NULL)
        fatal(0, "cannot create '%s'", output_path);
    generate(program, out);
    fclose(out);

    free_tree(program);
    free(source);

    printf("Compiled '%s' -> '%s' successfully.\n", input_path, output_path);
    return 0;
}




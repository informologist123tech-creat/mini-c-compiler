/* A tiny simulator that runs the .asm file made by the compiler.
   Usage: ./vm output.asm                                         */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define MAX_CODE   5000
#define MAX_VARS   100
#define MAX_LABELS 500
#define STACK_SIZE 1000

enum {
    I_PUSH, I_LOAD, I_STORE, I_ADD, I_SUB, I_MUL, I_DIV,
    I_LT, I_GT, I_EQ, I_NE, I_JMP, I_JZ, I_PRINT, I_PRINTC, I_HALT
};

/* kind: 0 = no argument, 1 = number, 2 = variable, 3 = label */
static const struct { const char *name; int op; int kind; } mnemonics[] = {
    {"PUSH", I_PUSH, 1},  {"LOAD", I_LOAD, 2},   {"STORE", I_STORE, 2},
    {"ADD", I_ADD, 0},    {"SUB", I_SUB, 0},     {"MUL", I_MUL, 0},
    {"DIV", I_DIV, 0},    {"LT", I_LT, 0},       {"GT", I_GT, 0},
    {"EQ", I_EQ, 0},      {"NE", I_NE, 0},       {"JMP", I_JMP, 3},
    {"JZ", I_JZ, 3},      {"PRINT", I_PRINT, 0}, {"PRINTC", I_PRINTC, 0},
    {"HALT", I_HALT, 0}
};
#define NUM_MNEMONICS ((int)(sizeof(mnemonics) / sizeof(mnemonics[0])))

typedef struct { int op; int arg; } Instr;

static Instr code[MAX_CODE];
static int ncode = 0;
static char var_names[MAX_VARS][64];
static int nvars = 0;
static char label_names[MAX_LABELS][64];
static int label_pos[MAX_LABELS];
static int nlabels = 0;
static long stack[STACK_SIZE];
static int sp = 0;

static void die(const char *fmt, ...)
{
    va_list args;
    fprintf(stderr, "VM error: ");
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    exit(1);
}

static int find_var(const char *name)
{
    int i;
    for (i = 0; i < nvars; i++)
        if (strcmp(var_names[i], name) == 0)
            return i;
    return -1;
}

static int find_label(const char *name)
{
    int i;
    for (i = 0; i < nlabels; i++)
        if (strcmp(label_names[i], name) == 0)
            return i;
    if (nlabels >= MAX_LABELS)
        die("too many labels");
    strcpy(label_names[nlabels], name);
    label_pos[nlabels] = -1;
    return nlabels++;
}

static void push(long v)
{
    if (sp >= STACK_SIZE)
        die("stack overflow");
    stack[sp++] = v;
}

static long pop(void)
{
    if (sp <= 0)
        die("stack underflow");
    return stack[--sp];
}

static void load_program(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    int mode = 0;       /* 0 = nothing yet, 1 = .data, 2 = .code */
    int lineno = 0;

    if (f == NULL)
        die("cannot open '%s'", path);

    while (fgets(line, sizeof(line), f) != NULL) {
        char *p = line;
        size_t len;
        lineno++;

        while (*p == ' ' || *p == '\t')
            p++;
        len = strlen(p);
        while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r' ||
                           p[len - 1] == ' '))
            p[--len] = '\0';
        if (len == 0)
            continue;

        if (strcmp(p, ".data") == 0) { mode = 1; continue; }
        if (strcmp(p, ".code") == 0) { mode = 2; continue; }

        if (mode == 1) {
            char name[64];
            if (sscanf(p, "VAR %63s", name) != 1)
                die("line %d: expected VAR name", lineno);
            if (nvars >= MAX_VARS)
                die("too many variables");
            strcpy(var_names[nvars++], name);
        } else if (mode == 2) {
            char mnem[32], arg[64];
            int n, k, id;

            if (p[len - 1] == ':') {            /* a label */
                p[len - 1] = '\0';
                id = find_label(p);
                if (label_pos[id] != -1)
                    die("line %d: label %s defined twice", lineno, p);
                label_pos[id] = ncode;
                continue;
            }

            n = sscanf(p, "%31s %63s", mnem, arg);
            for (k = 0; k < NUM_MNEMONICS; k++)
                if (strcmp(mnem, mnemonics[k].name) == 0)
                    break;
            if (k == NUM_MNEMONICS)
                die("line %d: unknown instruction %s", lineno, mnem);
            if ((mnemonics[k].kind == 0 && n != 1) ||
                (mnemonics[k].kind != 0 && n != 2))
                die("line %d: wrong number of arguments", lineno);
            if (ncode >= MAX_CODE)
                die("program too long");

            code[ncode].op = mnemonics[k].op;
            code[ncode].arg = 0;
            if (mnemonics[k].kind == 1) {
                code[ncode].arg = atoi(arg);
            } else if (mnemonics[k].kind == 2) {
                code[ncode].arg = find_var(arg);
                if (code[ncode].arg < 0)
                    die("line %d: unknown variable %s", lineno, arg);
            } else if (mnemonics[k].kind == 3) {
                code[ncode].arg = find_label(arg);
            }
            ncode++;
        } else {
            die("line %d: expected .data or .code first", lineno);
        }
    }
    fclose(f);

    {
        int i;
        for (i = 0; i < nlabels; i++)
            if (label_pos[i] == -1)
                die("label %s is used but never defined", label_names[i]);
    }
}

static int run(void)
{
    long values[MAX_VARS] = {0};    /* every variable starts at 0 */
    int pc = 0;
    long a, b;

    for (;;) {
        Instr in;
        if (pc < 0 || pc >= ncode)
            die("program ran past the end (missing HALT)");
        in = code[pc++];

        switch (in.op) {
        case I_PUSH:  push(in.arg); break;
        case I_LOAD:  push(values[in.arg]); break;
        case I_STORE: values[in.arg] = pop(); break;
        case I_ADD:   b = pop(); a = pop(); push(a + b); break;
        case I_SUB:   b = pop(); a = pop(); push(a - b); break;
        case I_MUL:   b = pop(); a = pop(); push(a * b); break;
        case I_DIV:
            b = pop(); a = pop();
            if (b == 0)
                die("division by zero while running");
            push(a / b);
            break;
        case I_LT:    b = pop(); a = pop(); push(a < b); break;
        case I_GT:    b = pop(); a = pop(); push(a > b); break;
        case I_EQ:    b = pop(); a = pop(); push(a == b); break;
        case I_NE:    b = pop(); a = pop(); push(a != b); break;
        case I_JMP:   pc = label_pos[in.arg]; break;
        case I_JZ:    if (pop() == 0) pc = label_pos[in.arg]; break;
        case I_PRINT: printf("%ld\n", pop()); break;
        case I_PRINTC: printf("%c\n", (int)pop()); break;
        case I_HALT:  return (int)pop();
        }
    }
}

int main(int argc, char *argv[])
{
    int result;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s program.asm\n", argv[0]);
        return 1;
    }
    load_program(argv[1]);
    result = run();
    printf("[program finished, return value %d]\n", result);
    return 0;
}

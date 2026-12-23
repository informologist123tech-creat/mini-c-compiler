#include "codegen.h"
#include "symtab.h"

static FILE *out;
static int label_count = 0;

/* same order as the OpType enum in ast.h */
static const char *op_names[] = {
    "ADD", "SUB", "MUL", "DIV", "LT", "GT", "EQ", "NE"
};

static int new_label(void)
{
    label_count++;
    return label_count;
}

/* Post-order: left side, right side, then the operator. */
static void gen_expr(Node *e)
{
    switch (e->type) {
    case N_NUM:
        fprintf(out, "    PUSH %d\n", e->value);
        break;
    case N_VAR:
        fprintf(out, "    LOAD %s\n", e->name);
        break;
    case N_BINOP:
        gen_expr(e->left);
        gen_expr(e->right);
        fprintf(out, "    %s\n", op_names[e->op]);
        break;
    default:
        break;
    }
}

static void gen_list(Node *n);

static void gen_statement(Node *n)
{
    switch (n->type) {
    case N_DECL:
        if (n->expr != NULL) {
            gen_expr(n->expr);
            fprintf(out, "    STORE %s\n", n->name);
        }
        break;
    case N_ASSIGN:
        gen_expr(n->expr);
        fprintf(out, "    STORE %s\n", n->name);
        break;
    case N_PRINT:
        gen_expr(n->expr);
        if (expr_type(n->expr) == TYPE_CHAR)
            fprintf(out, "    PRINTC\n");
        else
            fprintf(out, "    PRINT\n");
        break;
    case N_WHILE: {
        int start = new_label();
        int end = new_label();
        fprintf(out, "L%d:\n", start);
        gen_expr(n->expr);
        fprintf(out, "    JZ L%d\n", end);
        gen_list(n->body);
        fprintf(out, "    JMP L%d\n", start);
        fprintf(out, "L%d:\n", end);
        break;
    }
    case N_RETURN:
        gen_expr(n->expr);
        fprintf(out, "    HALT\n");
        break;
    default:
        break;
    }
}

static void gen_list(Node *n)
{
    for (; n != NULL; n = n->next)
        gen_statement(n);
}

void generate(Node *program, FILE *file)
{
    int i;

    out = file;
    label_count = 0;

    fprintf(out, ".data\n");
    for (i = 0; i < symtab_count(); i++)
        fprintf(out, "VAR %s\n", symtab_get(i)->name);

    fprintf(out, ".code\n");
    gen_list(program);
}

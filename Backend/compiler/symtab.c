#include <string.h>
#include "symtab.h"
#include "error.h"

static Symbol table[MAX_VARS];
static int count = 0;

void symtab_init(void)
{
    count = 0;
}

Symbol *symtab_lookup(const char *name)
{
    int i;
    for (i = 0; i < count; i++)
        if (strcmp(table[i].name, name) == 0)
            return &table[i];
    return NULL;
}

int symtab_add(const char *name, DataType type)
{
    if (symtab_lookup(name) != NULL)
        return 0;
    if (count >= MAX_VARS)
        return -1;
    strcpy(table[count].name, name);
    table[count].type = type;
    count++;
    return 1;
}

int symtab_count(void)
{
    return count;
}

Symbol *symtab_get(int index)
{
    return &table[index];
}

DataType expr_type(Node *e)
{
    if (e->type == N_NUM)
        return e->dtype;
    if (e->type == N_VAR) {
        Symbol *s = symtab_lookup(e->name);
        if (s != NULL)
            return s->type;
    }
    return TYPE_INT;    /* any calculation gives an int */
}

/* ---------- semantic checks ---------- */

static void check_expr(Node *e)
{
    switch (e->type) {
    case N_NUM:
        break;
    case N_VAR:
        if (symtab_lookup(e->name) == NULL)
            fatal(e->line, "variable '%s' is not declared", e->name);
        break;
    case N_BINOP:
        check_expr(e->left);
        check_expr(e->right);
        if (e->op == OP_DIV && e->right->type == N_NUM &&
            e->right->value == 0)
            fatal(e->line, "division by zero");
        break;
    default:
        break;
    }
}

/* A number stored in a char must fit in 0..127. */
static void check_char_range(DataType t, Node *e, int line)
{
    if (t == TYPE_CHAR && e->type == N_NUM &&
        (e->value < 0 || e->value > 127))
        fatal(line, "value %d does not fit in a char (0 to 127)", e->value);
}

static void check_list(Node *n)
{
    for (; n != NULL; n = n->next) {
        Symbol *s;
        int result;

        switch (n->type) {
        case N_DECL:
            if (n->expr != NULL) {
                check_expr(n->expr);
                check_char_range(n->dtype, n->expr, n->line);
            }
            result = symtab_add(n->name, n->dtype);
            if (result == 0)
                fatal(n->line, "variable '%s' is already declared", n->name);
            if (result < 0)
                fatal(n->line, "too many variables (maximum %d)", MAX_VARS);
            break;
        case N_ASSIGN:
            s = symtab_lookup(n->name);
            if (s == NULL)
                fatal(n->line, "variable '%s' is not declared", n->name);
            check_expr(n->expr);
            check_char_range(s->type, n->expr, n->line);
            break;
        case N_PRINT:
        case N_RETURN:
            check_expr(n->expr);
            break;
        case N_WHILE:
            check_expr(n->expr);
            check_list(n->body);
            break;
        default:
            break;
        }
    }
}

void check_program(Node *program)
{
    symtab_init();
    check_list(program);
}

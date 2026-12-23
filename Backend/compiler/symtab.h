#ifndef SYMTAB_H
#define SYMTAB_H

#include "ast.h"

#define MAX_VARS 100

typedef struct {
    char name[64];
    DataType type;
} Symbol;

void symtab_init(void);

/* Returns 1 if added, 0 if the name already exists, -1 if table is full. */
int symtab_add(const char *name, DataType type);

/* Returns the symbol, or NULL if the name was never declared. */
Symbol *symtab_lookup(const char *name);

int symtab_count(void);
Symbol *symtab_get(int index);

/* Walk the tree, fill the symbol table and report semantic errors
   (undeclared variable, declared twice, division by zero, ...). */
void check_program(Node *program);

/* Type of an expression: char only for a char literal or char variable. */
DataType expr_type(Node *e);

#endif

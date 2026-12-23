#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "ast.h"

/* Write the stack-machine assembly for the program to 'out'.
   check_program() must be called first (it fills the symbol table). */
void generate(Node *program, FILE *out);

#endif

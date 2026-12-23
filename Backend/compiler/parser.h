#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

/* Parse the whole program. Returns the first statement of main();
   the statements are linked with the 'next' field and the last one
   is always the return statement. Stops with an error if the code
   does not follow the grammar. */
Node *parse_program(const char *source);

/* Free the memory of a tree made by parse_program. */
void free_tree(Node *n);

#endif

#ifndef AST_H
#define AST_H

/* Shared definitions for the syntax tree (AST). */

typedef enum { TYPE_INT, TYPE_CHAR } DataType;

/* The order here must match the names in codegen.c */
typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV,
    OP_LT, OP_GT, OP_EQ, OP_NE
} OpType;

typedef enum {
    N_NUM,      /* number or char literal   */
    N_VAR,      /* use of a variable        */
    N_BINOP,    /* left op right            */
    N_DECL,     /* int a = expr;            */
    N_ASSIGN,   /* a = expr;                */
    N_PRINT,    /* print(expr);             */
    N_WHILE,    /* while (cond) { body }    */
    N_RETURN    /* return expr;             */
} NodeType;

typedef struct Node {
    NodeType type;
    int line;               /* source line, for error messages        */

    int value;              /* N_NUM: the number (or char code)       */
    char name[64];          /* N_VAR, N_DECL, N_ASSIGN: variable name */
    DataType dtype;         /* N_NUM, N_DECL: int or char             */
    OpType op;              /* N_BINOP: which operator                */

    struct Node *left;      /* N_BINOP: left operand                  */
    struct Node *right;     /* N_BINOP: right operand                 */
    struct Node *expr;      /* decl init (may be NULL), assign value,
                               print argument, return value,
                               while condition                        */
    struct Node *body;      /* N_WHILE: first statement of the body   */
    struct Node *next;      /* next statement in the same list        */
} Node;

#endif

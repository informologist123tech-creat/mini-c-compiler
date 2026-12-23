#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "lexer.h"
#include "error.h"

static Token cur;           /* the token we are looking at       */
static int prev_line = 1;   /* line of the token we just passed  */

static Node *parse_expr(void);
static Node *parse_statements(TokenType stop);

/* ---------- helpers ---------- */

static void advance(void)
{
    prev_line = cur.line;
    cur = lexer_next();
}

/* Check that the current token has the given type, then move on. */
static Token expect(TokenType type, const char *what)
{
    Token t = cur;
    if (cur.type != type) {
        /* a missing ';' is best reported on the line before */
        int line = (type == TOK_SEMI) ? prev_line : cur.line;
        fatal(line, "expected %s but found '%s'", what, cur.text);
    }
    advance();
    return t;
}

static Node *new_node(NodeType type, int line)
{
    Node *n = calloc(1, sizeof(Node));
    if (n == NULL)
        fatal(0, "out of memory");
    n->type = type;
    n->line = line;
    return n;
}

static Node *make_binop(OpType op, Node *left, Node *right, int line)
{
    Node *n = new_node(N_BINOP, line);
    n->op = op;
    n->left = left;
    n->right = right;
    return n;
}

/* ---------- expressions ---------- */

/* factor -> NUM | CHAR_LIT | ID | '(' expr ')' */
static Node *parse_factor(void)
{
    Node *n;

    if (cur.type == TOK_NUM) {
        n = new_node(N_NUM, cur.line);
        n->value = cur.value;
        n->dtype = TYPE_INT;
        advance();
        return n;
    }
    if (cur.type == TOK_CHAR_LIT) {
        n = new_node(N_NUM, cur.line);
        n->value = cur.value;
        n->dtype = TYPE_CHAR;
        advance();
        return n;
    }
    if (cur.type == TOK_ID) {
        n = new_node(N_VAR, cur.line);
        strcpy(n->name, cur.text);
        advance();
        return n;
    }
    if (cur.type == TOK_LPAREN) {
        advance();
        n = parse_expr();
        expect(TOK_RPAREN, "')'");
        return n;
    }
    fatal(cur.line, "expected a number, variable or '(' but found '%s'",
          cur.text);
    return NULL;
}

/* term -> factor ( ('*' | '/') factor )* */
static Node *parse_term(void)
{
    Node *left = parse_factor();

    while (cur.type == TOK_STAR || cur.type == TOK_SLASH) {
        OpType op = (cur.type == TOK_STAR) ? OP_MUL : OP_DIV;
        int line = cur.line;
        Node *right;
        advance();
        right = parse_factor();
        left = make_binop(op, left, right, line);
    }
    return left;
}

/* expr -> term ( ('+' | '-') term )* */
static Node *parse_expr(void)
{
    Node *left = parse_term();

    while (cur.type == TOK_PLUS || cur.type == TOK_MINUS) {
        OpType op = (cur.type == TOK_PLUS) ? OP_ADD : OP_SUB;
        int line = cur.line;
        Node *right;
        advance();
        right = parse_term();
        left = make_binop(op, left, right, line);
    }
    return left;
}

/* condition -> expr relop expr */
static Node *parse_condition(void)
{
    Node *left = parse_expr();
    OpType op = OP_LT;
    int line = cur.line;
    Node *right;

    switch (cur.type) {
    case TOK_LT: op = OP_LT; break;
    case TOK_GT: op = OP_GT; break;
    case TOK_EQ: op = OP_EQ; break;
    case TOK_NE: op = OP_NE; break;
    default:
        fatal(cur.line, "expected '<', '>', '==' or '!=' but found '%s'",
              cur.text);
    }
    advance();
    right = parse_expr();
    return make_binop(op, left, right, line);
}

/* ---------- statements ---------- */

/* declaration -> type ID ( '=' expr )? ';' */
static Node *parse_declaration(void)
{
    Node *n = new_node(N_DECL, cur.line);
    Token id;

    n->dtype = (cur.type == TOK_INT) ? TYPE_INT : TYPE_CHAR;
    advance();
    id = expect(TOK_ID, "a variable name");
    strcpy(n->name, id.text);
    if (cur.type == TOK_ASSIGN) {
        advance();
        n->expr = parse_expr();
    }
    expect(TOK_SEMI, "';'");
    return n;
}

/* assignment -> ID '=' expr ';' */
static Node *parse_assignment(void)
{
    Node *n = new_node(N_ASSIGN, cur.line);

    strcpy(n->name, cur.text);
    advance();
    expect(TOK_ASSIGN, "'='");
    n->expr = parse_expr();
    expect(TOK_SEMI, "';'");
    return n;
}

/* print -> 'print' '(' expr ')' ';' */
static Node *parse_print(void)
{
    Node *n = new_node(N_PRINT, cur.line);

    advance();
    expect(TOK_LPAREN, "'('");
    n->expr = parse_expr();
    expect(TOK_RPAREN, "')'");
    expect(TOK_SEMI, "';'");
    return n;
}

/* while -> 'while' '(' condition ')' '{' statement* '}' */
static Node *parse_while(void)
{
    Node *n = new_node(N_WHILE, cur.line);

    advance();
    expect(TOK_LPAREN, "'('");
    n->expr = parse_condition();
    expect(TOK_RPAREN, "')'");
    expect(TOK_LBRACE, "'{'");
    n->body = parse_statements(TOK_RBRACE);
    expect(TOK_RBRACE, "'}'");
    return n;
}

/* return_stmt -> 'return' expr ';' */
static Node *parse_return(void)
{
    Node *n = new_node(N_RETURN, cur.line);

    expect(TOK_RETURN, "'return'");
    n->expr = parse_expr();
    expect(TOK_SEMI, "';'");
    return n;
}

static Node *parse_statement(void)
{
    switch (cur.type) {
    case TOK_INT:
    case TOK_CHAR:   return parse_declaration();
    case TOK_ID:     return parse_assignment();
    case TOK_PRINT:  return parse_print();
    case TOK_WHILE:  return parse_while();
    default:
        fatal(cur.line, "expected a statement but found '%s'", cur.text);
    }
    return NULL;
}

/* Read statements until the 'stop' token (not consumed).
   Returns the first statement; they are linked with 'next'. */
static Node *parse_statements(TokenType stop)
{
    Node *first = NULL;
    Node *last = NULL;

    while (cur.type != stop) {
        Node *n;
        if (cur.type == TOK_EOF)
            fatal(cur.line, "unexpected end of file (missing '}'?)");
        if (stop == TOK_RETURN && cur.type == TOK_RBRACE)
            fatal(cur.line, "missing 'return' statement before '}'");
        n = parse_statement();
        if (first == NULL)
            first = n;
        else
            last->next = n;
        last = n;
    }
    return first;
}

/* program -> 'int' 'main' '(' ')' '{' statement* return_stmt '}' */
Node *parse_program(const char *source)
{
    Node *first, *ret, *p;

    lexer_init(source);
    advance();

    expect(TOK_INT, "'int'");
    expect(TOK_MAIN, "'main'");
    expect(TOK_LPAREN, "'('");
    expect(TOK_RPAREN, "')'");
    expect(TOK_LBRACE, "'{'");

    first = parse_statements(TOK_RETURN);
    ret = parse_return();
    expect(TOK_RBRACE, "'}'");

    if (cur.type != TOK_EOF)
        fatal(cur.line, "unexpected '%s' after the end of main()", cur.text);

    if (first == NULL)
        return ret;
    for (p = first; p->next != NULL; p = p->next)
        ;
    p->next = ret;
    return first;
}

void free_tree(Node *n)
{
    while (n != NULL) {
        Node *next = n->next;
        free_tree(n->left);
        free_tree(n->right);
        free_tree(n->expr);
        free_tree(n->body);
        free(n);
        n = next;
    }
}

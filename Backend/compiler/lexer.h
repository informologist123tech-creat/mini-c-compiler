#ifndef LEXER_H
#define LEXER_H

typedef enum {
    TOK_INT, TOK_CHAR, TOK_MAIN, TOK_RETURN, TOK_PRINT, TOK_WHILE,
    TOK_ID, TOK_NUM, TOK_CHAR_LIT,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_ASSIGN,
    TOK_LT, TOK_GT, TOK_EQ, TOK_NE,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE, TOK_SEMI,
    TOK_EOF
} TokenType;

typedef struct {
    TokenType type;
    char text[64];      /* the characters of the token, e.g. "count" */
    int value;          /* TOK_NUM: number, TOK_CHAR_LIT: char code  */
    int line;           /* line number in the source file            */
} Token;

/* Start reading from a source string. */
void lexer_init(const char *source);

/* Return the next token (TOK_EOF at the end). */
Token lexer_next(void);

#endif

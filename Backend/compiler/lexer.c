#include <ctype.h>
#include <string.h>
#include "lexer.h"
#include "error.h"

static const char *src;     /* the whole source code            */
static int pos;             /* current position in src          */
static int line;            /* current line number              */

static const struct {
    const char *word;
    TokenType type;
} keywords[] = {
    {"int", TOK_INT}, {"char", TOK_CHAR}, {"main", TOK_MAIN},
    {"return", TOK_RETURN}, {"print", TOK_PRINT}, {"while", TOK_WHILE}
};
#define NUM_KEYWORDS ((int)(sizeof(keywords) / sizeof(keywords[0])))

void lexer_init(const char *source)
{
    src = source;
    pos = 0;
    line = 1;
}

static Token make_token(TokenType type, const char *text)
{
    Token t;
    t.type = type;
    strncpy(t.text, text, sizeof(t.text) - 1);
    t.text[sizeof(t.text) - 1] = '\0';
    t.value = 0;
    t.line = line;
    return t;
}

/* Skip spaces, newlines and comments. */
static void skip_space(void)
{
    for (;;) {
        char c = src[pos];

        if (c == '\n') {
            line++;
            pos++;
        } else if (isspace((unsigned char)c)) {
            pos++;
        } else if (c == '/' && src[pos + 1] == '/') {
            while (src[pos] != '\0' && src[pos] != '\n')
                pos++;
        } else if (c == '/' && src[pos + 1] == '*') {
            pos += 2;
            while (src[pos] != '\0' &&
                   !(src[pos] == '*' && src[pos + 1] == '/')) {
                if (src[pos] == '\n')
                    line++;
                pos++;
            }
            if (src[pos] != '\0')
                pos += 2;
        } else {
            break;
        }
    }
}

Token lexer_next(void)
{
    char c;
    int i;

    skip_space();
    c = src[pos];

    if (c == '\0')
        return make_token(TOK_EOF, "end of file");

    /* keyword or identifier */
    if (isalpha((unsigned char)c) || c == '_') {
        char word[64];
        int n = 0;
        while (isalnum((unsigned char)src[pos]) || src[pos] == '_') {
            if (n < 63)
                word[n++] = src[pos];
            pos++;
        }
        word[n] = '\0';
        for (i = 0; i < NUM_KEYWORDS; i++)
            if (strcmp(word, keywords[i].word) == 0)
                return make_token(keywords[i].type, word);
        return make_token(TOK_ID, word);
    }

    /* number */
    if (isdigit((unsigned char)c)) {
        char digits[64];
        int n = 0;
        int value = 0;
        Token t;
        while (isdigit((unsigned char)src[pos])) {
            if (n >= 9)
                fatal(line, "number is too large");
            digits[n++] = src[pos];
            value = value * 10 + (src[pos] - '0');
            pos++;
        }
        digits[n] = '\0';
        t = make_token(TOK_NUM, digits);
        t.value = value;
        return t;
    }

    /* character literal such as 'A' */
    if (c == '\'') {
        char text[4];
        Token t;
        if (src[pos + 1] == '\0' || src[pos + 1] == '\n' ||
            src[pos + 2] != '\'')
            fatal(line, "bad character literal (use one character, like 'A')");
        text[0] = '\'';
        text[1] = src[pos + 1];
        text[2] = '\'';
        text[3] = '\0';
        t = make_token(TOK_CHAR_LIT, text);
        t.value = (unsigned char)src[pos + 1];
        pos += 3;
        return t;
    }

    /* operators and symbols */
    pos++;
    switch (c) {
    case '+': return make_token(TOK_PLUS, "+");
    case '-': return make_token(TOK_MINUS, "-");
    case '*': return make_token(TOK_STAR, "*");
    case '/': return make_token(TOK_SLASH, "/");
    case '(': return make_token(TOK_LPAREN, "(");
    case ')': return make_token(TOK_RPAREN, ")");
    case '{': return make_token(TOK_LBRACE, "{");
    case '}': return make_token(TOK_RBRACE, "}");
    case ';': return make_token(TOK_SEMI, ";");
    case '<': return make_token(TOK_LT, "<");
    case '>': return make_token(TOK_GT, ">");
    case '=':
        if (src[pos] == '=') {
            pos++;
            return make_token(TOK_EQ, "==");
        }
        return make_token(TOK_ASSIGN, "=");
    case '!':
        if (src[pos] == '=') {
            pos++;
            return make_token(TOK_NE, "!=");
        }
        break;
    }

    {
        char s[2];
        s[0] = c;
        s[1] = '\0';
        fatal(line, "unknown character '%s'", s);
    }
    return make_token(TOK_EOF, "end of file");   /* never reached */
}

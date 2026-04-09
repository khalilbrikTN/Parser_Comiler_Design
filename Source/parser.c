/*
 * CSCE 4101 - Compiler Design
 * Assignment 2: Recursive-Descent Parser for C- Language
 *
 * Grammar (after left-recursion elimination and left-factoring):
 *
 *  1.  program           -> Program ID { declaration-list statement-list }
 *  2.  declaration-list  -> var-declaration declaration-list'
 *      declaration-list' -> var-declaration declaration-list' | e
 *  3.  var-declaration   -> type-specifier ID ;
 *                         | type-specifier ID [ NUM ] ;
 *  4.  type-specifier    -> int | float
 *  5.  statement-list    -> statement statement-list' | e
 *      statement-list'   -> ; statement statement-list' | e
 *  6.  statement         -> assignment-stmt | compound-stmt
 *                         | selection-stmt  | iteration-stmt
 *  7.  assignment-stmt   -> ID var' = expression
 *  8.  var'              -> [ expression ] | e
 *  9.  compound-stmt     -> { statement-list }
 *  10. selection-stmt    -> if ( expression ) statement else-part
 *      else-part         -> else statement | e
 *  11. iteration-stmt    -> while ( expression ) statement
 *  12. expression        -> additive-expression [ relop additive-expression ]
 *  13. relop             -> <= | < | > | >= | == | !=
 *  14. additive-expression  -> term additive-expression'
 *      additive-expression' -> addop term additive-expression' | e
 *  15. addop             -> + | -
 *  16. term              -> factor term'
 *      term'             -> mulop factor term' | e
 *  17. mulop             -> * | /
 *  18. factor            -> ( expression ) | ID var' | NUM
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ================================================================
 *  TOKEN TYPES
 * ================================================================ */

#define MAX_TOKEN_LEN 256

typedef enum {
    /* Keywords */
    TK_PROGRAM, TK_INT, TK_FLOAT, TK_IF, TK_ELSE, TK_WHILE,
    /* Identifiers & Numbers */
    TK_ID, TK_NUM,
    /* Arithmetic Operators */
    TK_PLUS, TK_MINUS, TK_TIMES, TK_DIVIDE,
    /* Relational Operators */
    TK_LT, TK_LE, TK_GT, TK_GE, TK_EQ, TK_NEQ,
    /* Assignment */
    TK_ASSIGN,
    /* Punctuation */
    TK_SEMI,
    TK_LPAREN, TK_RPAREN,
    TK_LBRACK, TK_RBRACK,
    TK_LBRACE, TK_RBRACE,
    /* Special */
    TK_EOF, TK_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char      lexeme[MAX_TOKEN_LEN];
    int       line;
} Token;

/* ================================================================
 *  SCANNER (LEXER)
 * ================================================================ */

static FILE *src;
static int   lineNo = 1;
static int   pbChar = -2;   /* pushback buffer; -2 = empty */

/* Human-readable name for error messages */
static const char *tokenName(TokenType t) {
    switch (t) {
        case TK_PROGRAM: return "Program";
        case TK_INT:     return "int";
        case TK_FLOAT:   return "float";
        case TK_IF:      return "if";
        case TK_ELSE:    return "else";
        case TK_WHILE:   return "while";
        case TK_ID:      return "identifier";
        case TK_NUM:     return "number";
        case TK_PLUS:    return "+";
        case TK_MINUS:   return "-";
        case TK_TIMES:   return "*";
        case TK_DIVIDE:  return "/";
        case TK_LT:      return "<";
        case TK_LE:      return "<=";
        case TK_GT:      return ">";
        case TK_GE:      return ">=";
        case TK_EQ:      return "==";
        case TK_NEQ:     return "!=";
        case TK_ASSIGN:  return "=";
        case TK_SEMI:    return ";";
        case TK_LPAREN:  return "(";
        case TK_RPAREN:  return ")";
        case TK_LBRACK:  return "[";
        case TK_RBRACK:  return "]";
        case TK_LBRACE:  return "{";
        case TK_RBRACE:  return "}";
        case TK_EOF:     return "EOF";
        default:         return "<unknown>";
    }
}

static int sc_getc(void) {
    if (pbChar != -2) { int c = pbChar; pbChar = -2; return c; }
    int c = fgetc(src);
    if (c == '\n') lineNo++;
    return c;
}

static void sc_ungetc(int c) {
    if (c == '\n') lineNo--;
    pbChar = c;
}

/* Return the next token from the source file */
static Token nextToken(void) {
    Token tok;
    int   c;

    /* Skip whitespace and block comments */
    for (;;) {
        c = sc_getc();
        if (c == EOF) {
            tok.type = TK_EOF;
            strcpy(tok.lexeme, "EOF");
            tok.line = lineNo;
            return tok;
        }
        if (isspace(c)) continue;

        /* Check for block comment */
        if (c == '/') {
            int n = sc_getc();
            if (n == '*') {
                int prev = 0;
                for (;;) {
                    int ch = sc_getc();
                    if (ch == EOF) {
                        tok.type = TK_ERROR;
                        tok.line = lineNo;
                        strcpy(tok.lexeme, "unterminated comment");
                        return tok;
                    }
                    if (prev == '*' && ch == '/') break;
                    prev = ch;
                }
                continue;  /* restart whitespace-skip loop */
            }
            /* Not a comment: it's the division operator */
            sc_ungetc(n);
            tok.type = TK_DIVIDE;
            strcpy(tok.lexeme, "/");
            tok.line = lineNo;
            return tok;
        }
        break;
    }

    tok.line = lineNo;

    /* ---- Identifier or keyword ---- */
    if (isalpha(c) || c == '_') {
        int i = 0;
        tok.lexeme[i++] = (char)c;
        while ((c = sc_getc()) != EOF && (isalnum(c) || c == '_'))
            tok.lexeme[i++] = (char)c;
        if (c != EOF) sc_ungetc(c);
        tok.lexeme[i] = '\0';

        if      (!strcmp(tok.lexeme, "Program")) tok.type = TK_PROGRAM;
        else if (!strcmp(tok.lexeme, "int"))     tok.type = TK_INT;
        else if (!strcmp(tok.lexeme, "float"))   tok.type = TK_FLOAT;
        else if (!strcmp(tok.lexeme, "if"))      tok.type = TK_IF;
        else if (!strcmp(tok.lexeme, "else"))    tok.type = TK_ELSE;
        else if (!strcmp(tok.lexeme, "while"))   tok.type = TK_WHILE;
        else                                      tok.type = TK_ID;
        return tok;
    }

    /* ---- Integer or floating-point literal ---- */
    if (isdigit(c)) {
        int i = 0;
        tok.lexeme[i++] = (char)c;
        while ((c = sc_getc()) != EOF && isdigit(c))
            tok.lexeme[i++] = (char)c;
        if (c == '.') {
            tok.lexeme[i++] = '.';
            while ((c = sc_getc()) != EOF && isdigit(c))
                tok.lexeme[i++] = (char)c;
        }
        if (c != EOF) sc_ungetc(c);
        tok.lexeme[i] = '\0';
        tok.type = TK_NUM;
        return tok;
    }

    /* ---- Single- and double-character punctuation / operators ---- */
    switch (c) {
        case '+': tok.type = TK_PLUS;   strcpy(tok.lexeme, "+");  break;
        case '-': tok.type = TK_MINUS;  strcpy(tok.lexeme, "-");  break;
        case '*': tok.type = TK_TIMES;  strcpy(tok.lexeme, "*");  break;
        case ';': tok.type = TK_SEMI;   strcpy(tok.lexeme, ";");  break;
        case '(': tok.type = TK_LPAREN; strcpy(tok.lexeme, "(");  break;
        case ')': tok.type = TK_RPAREN; strcpy(tok.lexeme, ")");  break;
        case '[': tok.type = TK_LBRACK; strcpy(tok.lexeme, "[");  break;
        case ']': tok.type = TK_RBRACK; strcpy(tok.lexeme, "]");  break;
        case '{': tok.type = TK_LBRACE; strcpy(tok.lexeme, "{");  break;
        case '}': tok.type = TK_RBRACE; strcpy(tok.lexeme, "}");  break;
        case '<': {
            int n = sc_getc();
            if (n == '=') { tok.type = TK_LE; strcpy(tok.lexeme, "<="); }
            else { sc_ungetc(n); tok.type = TK_LT; strcpy(tok.lexeme, "<"); }
            break;
        }
        case '>': {
            int n = sc_getc();
            if (n == '=') { tok.type = TK_GE; strcpy(tok.lexeme, ">="); }
            else { sc_ungetc(n); tok.type = TK_GT; strcpy(tok.lexeme, ">"); }
            break;
        }
        case '=': {
            int n = sc_getc();
            if (n == '=') { tok.type = TK_EQ; strcpy(tok.lexeme, "=="); }
            else { sc_ungetc(n); tok.type = TK_ASSIGN; strcpy(tok.lexeme, "="); }
            break;
        }
        case '!': {
            int n = sc_getc();
            if (n == '=') { tok.type = TK_NEQ; strcpy(tok.lexeme, "!="); }
            else {
                sc_ungetc(n);
                tok.type = TK_ERROR;
                tok.lexeme[0] = (char)c; tok.lexeme[1] = '\0';
            }
            break;
        }
        default:
            tok.type = TK_ERROR;
            tok.lexeme[0] = (char)c; tok.lexeme[1] = '\0';
            break;
    }
    return tok;
}

/* ================================================================
 *  PARSER  (Recursive Descent)
 * ================================================================ */

static Token curTok;  /* Current lookahead token */

static void advance(void) {
    curTok = nextToken();
    /* Skip error tokens with a message */
    while (curTok.type == TK_ERROR) {
        fprintf(stderr, "Scanner Error at line %d: unrecognized character '%s'\n",
                curTok.line, curTok.lexeme);
        curTok = nextToken();
    }
}

/* Report syntax error and exit (no recovery required) */
static void syntaxError(const char *expected) {
    fprintf(stderr,
        "Syntax Error at line %d: found '%s', expected %s\n",
        curTok.line, curTok.lexeme, expected);
    exit(1);
}

/* Consume a token of the expected type, or report error */
static void match(TokenType t) {
    if (curTok.type == t) {
        advance();
    } else {
        char buf[128];
        snprintf(buf, sizeof(buf), "'%s'", tokenName(t));
        syntaxError(buf);
    }
}

/* TRUE if current token can begin a <statement> */
static int isStmtStart(void) {
    return curTok.type == TK_ID     ||
           curTok.type == TK_LBRACE ||
           curTok.type == TK_IF     ||
           curTok.type == TK_WHILE;
}

/* TRUE if current token is a relational operator */
static int isRelop(void) {
    TokenType t = curTok.type;
    return t == TK_LT || t == TK_LE ||
           t == TK_GT || t == TK_GE ||
           t == TK_EQ || t == TK_NEQ;
}

/* ---- Forward declarations ---- */
static void parseProgram(void);
static void parseDeclList(void);
static void parseDeclListP(void);
static void parseVarDecl(void);
static void parseTypeSpec(void);
static void parseStmtList(void);
static void parseStmtListP(void);
static void parseStmt(void);
static void parseAssignStmt(void);
static void parseVarP(void);
static void parseCompound(void);
static void parseSelection(void);
static void parseIteration(void);
static void parseExpr(void);
static void parseAddExpr(void);
static void parseAddExprP(void);
static void parseTerm(void);
static void parseTermP(void);
static void parseFactor(void);

/* ---------------------------------------------------------------
 * 1. program -> Program ID { declaration-list statement-list }
 * --------------------------------------------------------------- */
static void parseProgram(void) {
    match(TK_PROGRAM);
    match(TK_ID);
    match(TK_LBRACE);
    parseDeclList();
    parseStmtList();
    match(TK_RBRACE);
}

/* ---------------------------------------------------------------
 * 2. declaration-list  -> var-declaration declaration-list'
 *    declaration-list' -> var-declaration declaration-list' | e
 * --------------------------------------------------------------- */
static void parseDeclList(void) {
    parseVarDecl();
    parseDeclListP();
}

static void parseDeclListP(void) {
    if (curTok.type == TK_INT || curTok.type == TK_FLOAT) {
        parseVarDecl();
        parseDeclListP();
    }
    /* e */
}

/* ---------------------------------------------------------------
 * 3. var-declaration -> type-specifier ID ;
 *                     | type-specifier ID [ NUM ] ;
 * --------------------------------------------------------------- */
static void parseVarDecl(void) {
    parseTypeSpec();
    match(TK_ID);
    if (curTok.type == TK_SEMI) {
        match(TK_SEMI);
    } else if (curTok.type == TK_LBRACK) {
        match(TK_LBRACK);
        match(TK_NUM);
        match(TK_RBRACK);
        match(TK_SEMI);
    } else {
        syntaxError("';' or '['");
    }
}

/* ---------------------------------------------------------------
 * 4. type-specifier -> int | float
 * --------------------------------------------------------------- */
static void parseTypeSpec(void) {
    if      (curTok.type == TK_INT)   match(TK_INT);
    else if (curTok.type == TK_FLOAT) match(TK_FLOAT);
    else                               syntaxError("'int' or 'float'");
}

/* ---------------------------------------------------------------
 * 5. statement-list  -> statement statement-list' | e
 *    statement-list' -> ; statement statement-list' | e
 * --------------------------------------------------------------- */
static void parseStmtList(void) {
    if (isStmtStart()) {
        parseStmt();
        parseStmtListP();
    }
    /* e */
}

static void parseStmtListP(void) {
    if (curTok.type == TK_SEMI) {
        match(TK_SEMI);
        if (isStmtStart()) {
            parseStmt();
            parseStmtListP();
        }
        /* allow trailing ';' gracefully */
    }
    /* e */
}

/* ---------------------------------------------------------------
 * 6. statement -> assignment-stmt | compound-stmt
 *              | selection-stmt  | iteration-stmt
 * --------------------------------------------------------------- */
static void parseStmt(void) {
    switch (curTok.type) {
        case TK_ID:     parseAssignStmt(); break;
        case TK_LBRACE: parseCompound();   break;
        case TK_IF:     parseSelection();  break;
        case TK_WHILE:  parseIteration();  break;
        default:
            syntaxError("statement (identifier, '{', 'if', or 'while')");
    }
}

/* ---------------------------------------------------------------
 * 7. assignment-stmt -> var = expression
 * 8. var             -> ID | ID [ expression ]
 *
 * Unified (shared prefix ID):
 *    assignment-stmt -> ID var' = expression
 *    var'            -> [ expression ] | e
 * --------------------------------------------------------------- */
static void parseAssignStmt(void) {
    match(TK_ID);
    parseVarP();
    match(TK_ASSIGN);
    parseExpr();
}

/* var' -> [ expression ] | e   (also used in factor -> var) */
static void parseVarP(void) {
    if (curTok.type == TK_LBRACK) {
        match(TK_LBRACK);
        parseExpr();
        match(TK_RBRACK);
    }
    /* e */
}

/* ---------------------------------------------------------------
 * 9. compound-stmt -> { statement-list }
 * --------------------------------------------------------------- */
static void parseCompound(void) {
    match(TK_LBRACE);
    parseStmtList();
    match(TK_RBRACE);
}

/* ---------------------------------------------------------------
 * 10. selection-stmt -> if ( expression ) statement else-part
 *     else-part      -> else statement | e
 * --------------------------------------------------------------- */
static void parseSelection(void) {
    match(TK_IF);
    match(TK_LPAREN);
    parseExpr();
    match(TK_RPAREN);
    parseStmt();
    if (curTok.type == TK_ELSE) {
        match(TK_ELSE);
        parseStmt();
    }
    /* e for else-part */
}

/* ---------------------------------------------------------------
 * 11. iteration-stmt -> while ( expression ) statement
 * --------------------------------------------------------------- */
static void parseIteration(void) {
    match(TK_WHILE);
    match(TK_LPAREN);
    parseExpr();
    match(TK_RPAREN);
    parseStmt();
}

/* ---------------------------------------------------------------
 * 12. expression -> additive-expression [ relop additive-expression ]
 * --------------------------------------------------------------- */
static void parseExpr(void) {
    parseAddExpr();
    if (isRelop()) {
        advance();   /* consume the relop */
        parseAddExpr();
    }
}

/* ---------------------------------------------------------------
 * 14. additive-expression  -> term additive-expression'
 *     additive-expression' -> addop term additive-expression' | e
 *     addop                -> + | -
 * --------------------------------------------------------------- */
static void parseAddExpr(void) {
    parseTerm();
    parseAddExprP();
}

static void parseAddExprP(void) {
    if (curTok.type == TK_PLUS || curTok.type == TK_MINUS) {
        advance();
        parseTerm();
        parseAddExprP();
    }
    /* e */
}

/* ---------------------------------------------------------------
 * 16. term  -> factor term'
 *     term' -> mulop factor term' | e
 *     mulop -> * | /
 * --------------------------------------------------------------- */
static void parseTerm(void) {
    parseFactor();
    parseTermP();
}

static void parseTermP(void) {
    if (curTok.type == TK_TIMES || curTok.type == TK_DIVIDE) {
        advance();
        parseFactor();
        parseTermP();
    }
    /* e */
}

/* ---------------------------------------------------------------
 * 18. factor -> ( expression ) | ID var' | NUM
 * --------------------------------------------------------------- */
static void parseFactor(void) {
    if (curTok.type == TK_LPAREN) {
        match(TK_LPAREN);
        parseExpr();
        match(TK_RPAREN);
    } else if (curTok.type == TK_ID) {
        match(TK_ID);
        parseVarP();   /* handles optional [ expression ] */
    } else if (curTok.type == TK_NUM) {
        match(TK_NUM);
    } else {
        syntaxError("'(', identifier, or number");
    }
}

/* ================================================================
 *  MAIN
 * ================================================================ */

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <source_file>\n", argv[0]);
        return 1;
    }

    src = fopen(argv[1], "r");
    if (!src) {
        fprintf(stderr, "Error: cannot open file '%s'\n", argv[1]);
        return 1;
    }

    advance();       /* prime the lookahead */
    parseProgram();  /* parse the entire program */

    if (curTok.type != TK_EOF) {
        fprintf(stderr,
            "Syntax Error at line %d: unexpected token '%s' after end of program\n",
            curTok.line, curTok.lexeme);
        fclose(src);
        return 1;
    }

    printf("Parsing completed successfully.\n");
    fclose(src);
    return 0;
}

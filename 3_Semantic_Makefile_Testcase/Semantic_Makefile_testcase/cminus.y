/****************************************************/
/* File: cminus.y                                   */
/* The C-Minus Yacc/Bison specification file        */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/
%{
#define YYPARSER /* distinguishes Yacc output from other code files */

#include "globals.h"
#include "util.h"
#include "scan.h"
#include "parse.h"

#define YYSTYPE TreeNode *
static TreeNode * savedTree; /* stores syntax tree for later return */
static int yylex(void);
int yyerror(char * message);

static TreeNode * appendSibling(TreeNode * list, TreeNode * item)
{ if (list == NULL) return item;
  if (item == NULL) return list;
  TreeNode * t = list;
  while (t->sibling != NULL)
    t = t->sibling;
  t->sibling = item;
  return list;
}

static ExpType toArrayType(ExpType t)
{ return (t == Integer) ? IntegerArray : VoidArray;
}

%}

%token IF ELSE WHILE RETURN INT VOID
%token ID NUM
%token ASSIGN EQ NE LT LE GT GE PLUS MINUS TIMES OVER
%token LPAREN RPAREN LBRACE RBRACE LCURLY RCURLY SEMI COMMA
%token ERROR

%nonassoc IFX
%nonassoc ELSE

%% /* Grammar for C-Minus */

program
    : declaration_list
        { savedTree = $1; }
    ;

declaration_list
    : declaration_list declaration
        { $$ = appendSibling($1, $2); }
    | declaration
        { $$ = $1; }
    ;

declaration
    : var_declaration
        { $$ = $1; }
    | fun_declaration
        { $$ = $1; }
    ;

var_declaration
    : type_specifier ID SEMI
        { $$ = newDeclNode(VarK);
          $$->type = $1->type;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;
          free($1);
          free($2);
        }
    | type_specifier ID LBRACE NUM RBRACE SEMI
        { $$ = newDeclNode(VarK);
          $$->type = toArrayType($1->type);
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;
          $$->child[0] = $4;
          free($1);
          free($2);
        }
    ;

type_specifier
    : INT
        { $$ = newTypeNode(Integer);
          $$->lineno = @1.last_line;
        }
    | VOID
        { $$ = newTypeNode(Void);
          $$->lineno = @1.last_line;
        }
    ;

fun_declaration
    : type_specifier ID LPAREN params RPAREN compound_stmt
        { $$ = newDeclNode(FuncK);
          $$->type = $1->type;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;
          $$->child[0] = $4;
          $$->child[1] = $6;
          free($1);
          free($2);
        }
    ;

params
    : param_list
        { $$ = $1; }
    | VOID
        { $$ = newParamNode(VoidParamK);
          $$->type = Void;
          $$->lineno = @1.last_line;
        }
    ;

param_list
    : param_list COMMA param
        { $$ = appendSibling($1, $3); }
    | param
        { $$ = $1; }
    ;

param
    : type_specifier ID
        { $$ = newParamNode(VarParamK);
          $$->type = $1->type;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;
          free($1);
          free($2);
        }
    | type_specifier ID LBRACE RBRACE
        { $$ = newParamNode(VarParamK);
          $$->type = toArrayType($1->type);
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;
          free($1);
          free($2);
        }
    ;

compound_stmt
    : LCURLY local_declarations statement_list RCURLY
        { $$ = newStmtNode(CompK);
          $$->lineno = @4.last_line;
          $$->child[0] = $2;
          $$->child[1] = $3;
        }
    ;

local_declarations
    : local_declarations var_declaration
        { $$ = appendSibling($1, $2); }
    | /* empty */
        { $$ = NULL; }
    ;

statement_list
    : statement_list statement
        { $$ = appendSibling($1, $2); }
    | /* empty */
        { $$ = NULL; }
    ;

statement
    : expression_stmt
        { $$ = $1; }
    | compound_stmt
        { $$ = $1; }
    | selection_stmt
        { $$ = $1; }
    | iteration_stmt
        { $$ = $1; }
    | return_stmt
        { $$ = $1; }
    ;

expression_stmt
    : expression SEMI
        { $$ = $1; }
    | SEMI
        { $$ = NULL; }
    ;

selection_stmt
    : IF LPAREN expression RPAREN statement %prec IFX
        { $$ = newStmtNode(IfK);
          $$->lineno = ($5 != NULL) ? $5->lineno : @5.last_line;
          $$->child[0] = $3;
          $$->child[1] = $5;
        }
    | IF LPAREN expression RPAREN statement ELSE statement
        { $$ = newStmtNode(IfK);
          $$->lineno = ($7 != NULL) ? $7->lineno : @7.last_line;
          $$->child[0] = $3;
          $$->child[1] = $5;
          $$->child[2] = $7;
        }
    ;

iteration_stmt
    : WHILE LPAREN expression RPAREN statement
        { $$ = newStmtNode(WhileK);
          $$->lineno = ($5 != NULL) ? $5->lineno : @5.last_line;
          $$->child[0] = $3;
          $$->child[1] = $5;
        }
    ;

return_stmt
    : RETURN SEMI
        { $$ = newStmtNode(ReturnK);
          $$->lineno = @2.last_line;
        }
    | RETURN expression SEMI
        { $$ = newStmtNode(ReturnK);
          $$->lineno = @3.last_line;
          $$->child[0] = $2;
        }
    ;

expression
    : var ASSIGN expression
        { $$ = newExpNode(AssignK);
          $$->lineno = $1->lineno;
          $$->child[0] = $1;
          $$->child[1] = $3;
        }
    | simple_expression
        { $$ = $1; }
    ;

var
    : ID
        { $$ = $1; }
    | ID LBRACE expression RBRACE
        { $$ = $1;
          $$->child[0] = $3;
        }
    ;

simple_expression
    : additive_expression relop additive_expression
        { $$ = $2;
          $$->lineno = $1->lineno;
          $$->child[0] = $1;
          $$->child[1] = $3;
        }
    | additive_expression
        { $$ = $1; }
    ;

relop
    : LE { $$ = newExpNode(OpK); $$->attr.op = LE; $$->lineno = @1.last_line; }
    | LT { $$ = newExpNode(OpK); $$->attr.op = LT; $$->lineno = @1.last_line; }
    | GT { $$ = newExpNode(OpK); $$->attr.op = GT; $$->lineno = @1.last_line; }
    | GE { $$ = newExpNode(OpK); $$->attr.op = GE; $$->lineno = @1.last_line; }
    | EQ { $$ = newExpNode(OpK); $$->attr.op = EQ; $$->lineno = @1.last_line; }
    | NE { $$ = newExpNode(OpK); $$->attr.op = NE; $$->lineno = @1.last_line; }
    ;

additive_expression
    : additive_expression addop term
        { $$ = $2;
          $$->lineno = $1->lineno;
          $$->child[0] = $1;
          $$->child[1] = $3;
        }
    | term
        { $$ = $1; }
    ;

addop
    : PLUS  { $$ = newExpNode(OpK); $$->attr.op = PLUS; $$->lineno = @1.last_line; }
    | MINUS { $$ = newExpNode(OpK); $$->attr.op = MINUS; $$->lineno = @1.last_line; }
    ;

term
    : term mulop factor
        { $$ = $2;
          $$->lineno = $1->lineno;
          $$->child[0] = $1;
          $$->child[1] = $3;
        }
    | factor
        { $$ = $1; }
    ;

mulop
    : TIMES { $$ = newExpNode(OpK); $$->attr.op = TIMES; $$->lineno = @1.last_line; }
    | OVER  { $$ = newExpNode(OpK); $$->attr.op = OVER; $$->lineno = @1.last_line; }
    ;

factor
    : LPAREN expression RPAREN
        { $$ = $2; }
    | var
        { $$ = $1; }
    | call
        { $$ = $1; }
    | NUM
        { $$ = $1; }
    ;

call
    : ID LPAREN args RPAREN
        { $$ = newExpNode(CallK);
          $$->attr.name = $1->attr.name;
          $$->lineno = $1->lineno;
          $$->child[0] = $3;
          free($1);
        }
    ;

args
    : arg_list
        { $$ = $1; }
    | /* empty */
        { $$ = NULL; }
    ;

arg_list
    : arg_list COMMA expression
        { $$ = appendSibling($1, $3); }
    | expression
        { $$ = $1; }
    ;

%%

int yyerror(char * message)
{ fprintf(listing,"Syntax error at line %d: %s\n",lineno,message);
  fprintf(listing,"Current token: ");
  printToken(yychar,tokenString);
  Error = TRUE;
  return 0;
}

static int yylex(void)
{ int tok = getToken();
  yylloc.first_line = yylloc.last_line = lineno;
  if (tok == ID)
  { yylval = newExpNode(IdK);
    yylval->attr.name = copyString(tokenString);
    yylval->lineno = lineno;
  }
  else if (tok == NUM)
  { yylval = newExpNode(ConstK);
    yylval->attr.val = atoi(tokenString);
    yylval->lineno = lineno;
  }
  else
  { yylval = NULL;
  }
  return tok;
}

TreeNode * parse(void)
{ yyparse();
  return savedTree;
}

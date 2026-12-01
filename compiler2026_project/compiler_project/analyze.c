/****************************************************/
/* File: analyze.c                                  */
/* Semantic analyzer implementation                 */
/* for the C-Minus compiler                         */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include "globals.h"
#include "symtab.h"
#include "analyze.h"

static void reportRedefined(const char * name, int lineno, BucketList existing)
{ LineList ll = existing->lines;
  fprintf(listing, "Error: Symbol \"%s\" is redefined at line %d (already defined at line ",
          name, lineno);
  while (ll != NULL)
  { fprintf(listing, "%d", ll->lineno);
    if (ll->next != NULL) fprintf(listing, " ");
    ll = ll->next;
  }
  fprintf(listing, ")\n");
  Error = TRUE;
  st_add_lineno(existing, lineno);
}

static void initBuiltins(ScopeList globalScope)
{ BucketList inputSym;
  BucketList outputSym;
  ScopeList outputScope;

  inputSym = st_insert(globalScope, "input", FuncSym, Integer, 0);
  inputSym->paramCount = 0;

  outputSym = st_insert(globalScope, "output", FuncSym, Void, 0);
  outputScope = scope_create("output", globalScope);
  st_insert(outputScope, "value", VarSym, Integer, 0);
  st_add_param(outputSym, "value", Integer);
}

static void buildSymtabRec(TreeNode * t, ScopeList scope, int isFuncBody, BucketList currentFunc)
{ while (t != NULL)
  { switch (t->nodekind)
    { case DeclK:
        if (t->kind.decl == VarK)
        { BucketList existing;
          if (t->type == Void || t->type == VoidArray)
          { fprintf(listing, "Error: The void-type variable is declared at line %d (name : \"%s\")\n",
                    t->lineno, t->attr.name);
            Error = TRUE;
          }
          existing = st_lookup_excluding_parent(scope, t->attr.name);
          if (existing != NULL)
            reportRedefined(t->attr.name, t->lineno, existing);
          else
            st_insert(scope, t->attr.name, VarSym, t->type, t->lineno);
        }
        else if (t->kind.decl == FuncK)
        { BucketList existing = st_lookup_excluding_parent(scope, t->attr.name);
          BucketList funcSym = NULL;
          ScopeList funcScope;
          if (existing != NULL)
          { reportRedefined(t->attr.name, t->lineno, existing);
          }
          else
          { funcSym = st_insert(scope, t->attr.name, FuncSym, t->type, t->lineno);
          }
          funcScope = scope_create(t->attr.name, scope);
          t->scope = funcScope;
          buildSymtabRec(t->child[0], funcScope, FALSE, funcSym);
          buildSymtabRec(t->child[1], funcScope, TRUE, funcSym);
        }
        break;

      case ParamK:
        if (t->kind.param == VarParamK)
        { BucketList existing;
          if (t->type == Void || t->type == VoidArray)
          { fprintf(listing, "Error: The void-type variable is declared at line %d (name : \"%s\")\n",
                    t->lineno, t->attr.name);
            Error = TRUE;
          }
          existing = st_lookup_excluding_parent(scope, t->attr.name);
          if (existing != NULL)
            reportRedefined(t->attr.name, t->lineno, existing);
          else
            st_insert(scope, t->attr.name, VarSym, t->type, t->lineno);
          if (currentFunc != NULL)
            st_add_param(currentFunc, t->attr.name, t->type);
        }
        break;

      case StmtK:
        if (t->kind.stmt == CompK)
        { ScopeList blockScope = isFuncBody ? scope : scope_create(scope->name, scope);
          t->scope = blockScope;
          buildSymtabRec(t->child[0], blockScope, FALSE, currentFunc);
          buildSymtabRec(t->child[1], blockScope, FALSE, currentFunc);
        }
        else
        { int i;
          for (i = 0; i < MAXCHILDREN; i++)
            buildSymtabRec(t->child[i], scope, FALSE, currentFunc);
        }
        break;

      case ExpK:
        if (t->kind.exp == IdK)
        { BucketList sym = st_lookup(scope, t->attr.name);
          if (sym == NULL)
          { fprintf(listing, "Error: undeclared variable \"%s\" is used at line %d\n",
                    t->attr.name, t->lineno);
            Error = TRUE;
            st_insert(scope, t->attr.name, VarSym, Undetermined, t->lineno);
          }
          else
          { st_add_lineno(sym, t->lineno);
          }
          buildSymtabRec(t->child[0], scope, FALSE, currentFunc);
        }
        else if (t->kind.exp == CallK)
        { BucketList sym = st_lookup(scope, t->attr.name);
          if (sym == NULL)
          { fprintf(listing, "Error: undeclared function \"%s\" is called at line %d\n",
                    t->attr.name, t->lineno);
            Error = TRUE;
            sym = st_insert(scope_global(), t->attr.name, FuncSym, Undetermined, t->lineno);
            sym->paramCount = -1;
          }
          else
          { st_add_lineno(sym, t->lineno);
          }
          buildSymtabRec(t->child[0], scope, FALSE, currentFunc);
        }
        else
        { int i;
          for (i = 0; i < MAXCHILDREN; i++)
            buildSymtabRec(t->child[i], scope, FALSE, currentFunc);
        }
        break;

      default:
        break;
    }
    t = t->sibling;
  }
}

void buildSymtab(TreeNode * syntaxTree)
{ ScopeList globalScope = scope_create("global", NULL);
  initBuiltins(globalScope);
  buildSymtabRec(syntaxTree, globalScope, FALSE, NULL);
  if (TraceAnalyze)
    printSymTab(listing);
}

static void typeCheckRec(TreeNode * t, ScopeList scope, ExpType currentFuncReturnType)
{ while (t != NULL)
  { switch (t->nodekind)
    { case DeclK:
        if (t->kind.decl == FuncK)
        { typeCheckRec(t->child[0], t->scope, t->type);
          typeCheckRec(t->child[1], t->scope, t->type);
        }
        break;

      case ParamK:
        break;

      case StmtK:
        if (t->kind.stmt == CompK)
        { typeCheckRec(t->child[0], t->scope, currentFuncReturnType);
          typeCheckRec(t->child[1], t->scope, currentFuncReturnType);
        }
        else if (t->kind.stmt == IfK)
        { typeCheckRec(t->child[0], scope, currentFuncReturnType);
          typeCheckRec(t->child[1], scope, currentFuncReturnType);
          typeCheckRec(t->child[2], scope, currentFuncReturnType);
          if (t->child[0] != NULL && t->child[0]->type != Integer)
          { fprintf(listing, "Error: invalid condition at line %d\n", t->lineno);
            Error = TRUE;
          }
        }
        else if (t->kind.stmt == WhileK)
        { typeCheckRec(t->child[0], scope, currentFuncReturnType);
          typeCheckRec(t->child[1], scope, currentFuncReturnType);
          if (t->child[0] != NULL && t->child[0]->type != Integer)
          { fprintf(listing, "Error: invalid condition at line %d\n", t->lineno);
            Error = TRUE;
          }
        }
        else if (t->kind.stmt == ReturnK)
        { typeCheckRec(t->child[0], scope, currentFuncReturnType);
          if (currentFuncReturnType == Void)
          { if (t->child[0] != NULL)
            { fprintf(listing, "Error: Invalid return at line %d\n", t->lineno);
              Error = TRUE;
            }
          }
          else
          { if (t->child[0] == NULL || t->child[0]->type != Integer)
            { fprintf(listing, "Error: Invalid return at line %d\n", t->lineno);
              Error = TRUE;
            }
          }
        }
        break;

      case ExpK:
        switch (t->kind.exp)
        { case ConstK:
            t->type = Integer;
            break;

          case IdK:
          { BucketList sym = st_lookup(scope, t->attr.name);
            if (t->child[0] != NULL)
            { typeCheckRec(t->child[0], scope, currentFuncReturnType);
              if (sym == NULL || sym->kind != VarSym || sym->type != IntegerArray)
              { fprintf(listing,
                        "Error: Invalid array indexing at line %d (name : \"%s\"). indexing can only allowed for int[] variables\n",
                        t->lineno, t->attr.name);
                Error = TRUE;
              }
              if (t->child[0]->type != Integer)
              { fprintf(listing,
                        "Error: Invalid array indexing at line %d (name : \"%s\"). indicies should be integer\n",
                        t->lineno, t->attr.name);
                Error = TRUE;
              }
              if (sym != NULL && sym->kind == VarSym && sym->type == IntegerArray)
                t->type = Integer;
              else
                t->type = Undetermined;
            }
            else
            { if (sym == NULL || sym->kind != VarSym)
                t->type = Undetermined;
              else
                t->type = sym->type;
            }
            break;
          }

          case CallK:
          { BucketList sym = st_lookup(scope, t->attr.name);
            int validCall = TRUE;
            typeCheckRec(t->child[0], scope, currentFuncReturnType);
            if (sym == NULL || sym->kind != FuncSym || sym->paramCount < 0)
            { validCall = FALSE;
            }
            else
            { TreeNode * arg = t->child[0];
              ParamInfo param = sym->params;
              while (arg != NULL && param != NULL)
              { if (arg->type != param->type || arg->type == Void || arg->type == Undetermined)
                { validCall = FALSE;
                  break;
                }
                arg = arg->sibling;
                param = param->next;
              }
              if (arg != NULL || param != NULL)
                validCall = FALSE;
            }
            if (!validCall)
            { fprintf(listing, "Error: Invalid function call at line %d (name : \"%s\")\n",
                      t->lineno, t->attr.name);
              Error = TRUE;
            }
            if (sym != NULL && sym->kind == FuncSym)
              t->type = sym->type;
            else
              t->type = Undetermined;
            break;
          }

          case OpK:
            typeCheckRec(t->child[0], scope, currentFuncReturnType);
            typeCheckRec(t->child[1], scope, currentFuncReturnType);
            if (t->child[0]->type != Integer || t->child[1]->type != Integer)
            { fprintf(listing, "Error: invalid operation at line %d\n", t->lineno);
              Error = TRUE;
              t->type = Undetermined;
            }
            else
            { t->type = Integer;
            }
            break;

          case AssignK:
            typeCheckRec(t->child[0], scope, currentFuncReturnType);
            typeCheckRec(t->child[1], scope, currentFuncReturnType);
            if (t->child[0]->type == t->child[1]->type &&
                (t->child[0]->type == Integer || t->child[0]->type == IntegerArray))
            { t->type = t->child[0]->type;
            }
            else
            { fprintf(listing, "Error: invalid assignment at line %d\n", t->lineno);
              Error = TRUE;
              t->type = Undetermined;
            }
            break;

          default:
            break;
        }
        break;

      default:
        break;
    }
    t = t->sibling;
  }
}

void typeCheck(TreeNode * syntaxTree)
{ typeCheckRec(syntaxTree, scope_global(), Void);
}

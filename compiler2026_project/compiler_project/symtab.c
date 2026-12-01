/****************************************************/
/* File: symtab.c                                   */
/* Symbol table implementation for C-Minus compiler */
/* Supports nested scopes via parent-linked hash    */
/* tables                                           */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

/* SHIFT is the power of two used as multiplier
   in hash function */
#define SHIFT 4

static ScopeList scopeListHead = NULL;
static ScopeList scopeListTail = NULL;
static ScopeList globalScope = NULL;

static int hash(const char * key)
{ int temp = 0;
  int i = 0;
  while (key[i] != '\0')
  { temp = ((temp << SHIFT) + key[i]) % SIZE;
    ++i;
  }
  return temp;
}

static char * symCopyString(const char * s)
{ char * t;
  if (s == NULL) return NULL;
  t = (char *) malloc(strlen(s) + 1);
  if (t != NULL) strcpy(t, s);
  return t;
}

static const char * symTypeStr(ExpType type)
{ switch (type)
  { case Void: return "void";
    case Integer: return "int";
    case VoidArray: return "void[]";
    case IntegerArray: return "int[]";
    case Undetermined: return "undetermined";
    default: return "unknown";
  }
}

static const char * symKindStr(SymbolKind kind)
{ return (kind == FuncSym) ? "Function" : "Variable";
}

ScopeList scope_create(const char * name, ScopeList parent)
{ int i;
  ScopeList s = (ScopeList) malloc(sizeof(struct ScopeListRec));
  s->name = symCopyString(name);
  s->nestedLevel = (parent == NULL) ? 0 : parent->nestedLevel + 1;
  s->location = 0;
  s->parent = parent;
  s->next = NULL;
  for (i = 0; i < SIZE; ++i)
    s->hashTable[i] = NULL;
  if (scopeListHead == NULL)
  { scopeListHead = scopeListTail = s;
    globalScope = s;
  }
  else
  { scopeListTail->next = s;
    scopeListTail = s;
  }
  return s;
}

ScopeList scope_global(void)
{ return globalScope;
}

BucketList st_insert(ScopeList scope, const char * name, SymbolKind kind, ExpType type, int lineno)
{ int h = hash(name);
  BucketList l = (BucketList) malloc(sizeof(struct BucketListRec));
  l->name = symCopyString(name);
  l->kind = kind;
  l->type = type;
  l->lines = (LineList) malloc(sizeof(struct LineListRec));
  l->lines->lineno = lineno;
  l->lines->next = NULL;
  l->memloc = scope->location++;
  l->params = NULL;
  l->paramCount = 0;
  l->next = scope->hashTable[h];
  scope->hashTable[h] = l;
  return l;
}

void st_add_lineno(BucketList l, int lineno)
{ LineList t;
  if (l == NULL) return;
  t = l->lines;
  while (t->next != NULL) t = t->next;
  t->next = (LineList) malloc(sizeof(struct LineListRec));
  t->next->lineno = lineno;
  t->next->next = NULL;
}

void st_add_param(BucketList funcSym, const char * paramName, ExpType paramType)
{ ParamInfo p;
  ParamInfo cur;
  if (funcSym == NULL) return;
  p = (ParamInfo) malloc(sizeof(struct ParamInfoRec));
  p->name = symCopyString(paramName);
  p->type = paramType;
  p->next = NULL;
  if (funcSym->params == NULL)
  { funcSym->params = p;
  }
  else
  { cur = funcSym->params;
    while (cur->next != NULL) cur = cur->next;
    cur->next = p;
  }
  if (funcSym->paramCount >= 0)
    funcSym->paramCount++;
}

BucketList st_lookup_excluding_parent(ScopeList scope, const char * name)
{ int h;
  BucketList l;
  if (scope == NULL || name == NULL) return NULL;
  h = hash(name);
  l = scope->hashTable[h];
  while ((l != NULL) && (strcmp(name, l->name) != 0))
    l = l->next;
  return l;
}

BucketList st_lookup(ScopeList scope, const char * name)
{ ScopeList s = scope;
  while (s != NULL)
  { BucketList l = st_lookup_excluding_parent(s, name);
    if (l != NULL) return l;
    s = s->parent;
  }
  return NULL;
}

static int scopeHasSymbols(ScopeList s)
{ int i;
  for (i = 0; i < SIZE; ++i)
    if (s->hashTable[i] != NULL) return 1;
  return 0;
}

void printSymTab(FILE * listing)
{ int i;
  ScopeList s;

  fprintf(listing,"\n\n< Symbol Table >\n");
  fprintf(listing," Symbol Name   Symbol Kind   Symbol Type    Scope Name   Location  Line Numbers\n");
  fprintf(listing,"-------------  -----------  -------------  ------------  --------  ------------\n");
  for (s = scopeListHead; s != NULL; s = s->next)
  { for (i = 0; i < SIZE; ++i)
    { BucketList l = s->hashTable[i];
      while (l != NULL)
      { LineList t = l->lines;
        fprintf(listing,"%-15s%-13s%-15s%-14s%-9d",
                l->name, symKindStr(l->kind), symTypeStr(l->type),
                s->name, l->memloc);
        while (t != NULL)
        { fprintf(listing,"%4d ",t->lineno);
          t = t->next;
        }
        fprintf(listing,"\n");
        l = l->next;
      }
    }
  }

  fprintf(listing,"\n\n< Functions >\n");
  fprintf(listing,"Function Name   Return Type   Parameter Name  Parameter Type\n");
  fprintf(listing,"-------------  -------------  --------------  --------------\n");
  if (globalScope != NULL)
  { for (i = 0; i < SIZE; ++i)
    { BucketList l = globalScope->hashTable[i];
      while (l != NULL)
      { if (l->kind == FuncSym)
        { if (l->paramCount == 0)
          { fprintf(listing,"%-15s%-15s%-16s%-12s\n",
                    l->name, symTypeStr(l->type), "", "void");
          }
          else if (l->paramCount < 0)
          { fprintf(listing,"%-15s%-15s%-16s%-12s\n",
                    l->name, symTypeStr(l->type), "", "undetermined");
          }
          else
          { ParamInfo p = l->params;
            fprintf(listing,"%-15s%-14s\n", l->name, symTypeStr(l->type));
            while (p != NULL)
            { fprintf(listing,"%-15s%-15s%-16s%-12s\n",
                      "-", "-", p->name, symTypeStr(p->type));
              p = p->next;
            }
          }
        }
        l = l->next;
      }
    }
  }

  fprintf(listing,"\n\n< Global Symbols >\n");
  fprintf(listing," Symbol Name   Symbol Kind   Symbol Type\n");
  fprintf(listing,"-------------  -----------  -------------\n");
  if (globalScope != NULL)
  { for (i = 0; i < SIZE; ++i)
    { BucketList l = globalScope->hashTable[i];
      while (l != NULL)
      { fprintf(listing,"%-15s%-13s%-13s\n",
                l->name, symKindStr(l->kind), symTypeStr(l->type));
        l = l->next;
      }
    }
  }

  fprintf(listing,"\n\n< Scopes >\n");
  fprintf(listing," Scope Name   Nested Level   Symbol Name   Symbol Type\n");
  fprintf(listing,"------------  ------------  -------------  -----------\n");
  for (s = scopeListHead; s != NULL; s = s->next)
  { if (s == globalScope) continue;
    if (!scopeHasSymbols(s)) continue;
    for (i = 0; i < SIZE; ++i)
    { BucketList l = s->hashTable[i];
      while (l != NULL)
      { fprintf(listing,"%-14s%-14d%-15s%-11s\n",
                s->name, s->nestedLevel, l->name, symTypeStr(l->type));
        l = l->next;
      }
    }
    fprintf(listing,"\n");
  }
}

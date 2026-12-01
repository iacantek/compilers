/****************************************************/
/* File: symtab.h                                   */
/* Symbol table interface for the C-Minus compiler  */
/* (supports nested scopes and type information)    */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#ifndef _SYMTAB_H_
#define _SYMTAB_H_

#include "globals.h"

#define SIZE 211

typedef enum { VarSym, FuncSym } SymbolKind;

typedef struct LineListRec
   { int lineno;
     struct LineListRec * next;
   } * LineList;

typedef struct ParamInfoRec
   { char * name;
     ExpType type;
     struct ParamInfoRec * next;
   } * ParamInfo;

typedef struct BucketListRec
   { char * name;
     SymbolKind kind;
     ExpType type;
     LineList lines;
     int memloc;
     ParamInfo params;
     int paramCount; /* 0 for void, -1 for undetermined/undeclared */
     struct BucketListRec * next;
   } * BucketList;

typedef struct ScopeListRec
   { char * name;
     int nestedLevel;
     int location;
     BucketList hashTable[SIZE];
     struct ScopeListRec * parent;
     struct ScopeListRec * next;
   } * ScopeList;

ScopeList scope_create(const char * name, ScopeList parent);
ScopeList scope_global(void);

BucketList st_insert(ScopeList scope, const char * name, SymbolKind kind, ExpType type, int lineno);
void st_add_lineno(BucketList l, int lineno);
void st_add_param(BucketList funcSym, const char * paramName, ExpType paramType);

BucketList st_lookup(ScopeList scope, const char * name);
BucketList st_lookup_excluding_parent(ScopeList scope, const char * name);

void printSymTab(FILE * listing);

#endif

/* Copyright (c) 2026 bhgv
 * EN: State shared by AS3 scope discovery, declaration indexing and name lookup.
 * RU: Состояние поиска областей, индексации деклараций и привязки имён AS3.
 */
#ifndef AS3_BINDING_INTERNAL_H
#define AS3_BINDING_INTERNAL_H
#include "frontend.h"


/* EN: Working state keyed by node index plus one. Zero represents file scope.
 * RU: Рабочее состояние по индексу узла плюс один. Ноль обозначает область файла. */
typedef struct
{
    size_t scope;     /* Lexical scope inherited by children. */
    size_t hoist;     /* Package, class or callable containing var declarations. */
    size_t callable;  /* Innermost callable containing this site. */
    size_t outer;     /* Lexical scope outside this site. */
    size_t imports;   /* First import in this scope, or zero. */
    size_t uses;      /* First namespace directive in this scope, or zero. */
    size_t next;      /* Next import or directive in the same scope, or zero. */
    size_t modifier;  /* Custom namespace modifier, or zero. */
    char *name;       /* Owned normalized spelling, initialized on demand. */
} As3BindSite;


/* EN: One declaration or qualified alias in the hash index.
 * RU: Одна декларация или полное имя в хеш-индексе. */
typedef struct
{
    const char *name; /* Borrowed from a site, or built for a package alias. */
    char *alias;      /* Owned fully qualified alias, or null. */
    size_t scope;     /* Scope key, as site ID or synthetic qualified scope. */
    size_t ns;        /* Namespace declaration site ID, or zero. */
    size_t target;    /* Definition syntax index. */
    size_t next;      /* Next entry in the hash bucket, or zero. */
} As3BindSymbol;


/* EN: State confined to one analysis call after syntax collection.
 * RU: Состояние одного вызова анализа после сбора синтаксиса. */
typedef struct
{
    const char *source;               /* Borrowed validated input bytes. */
    const As3BindingOptions *options;  /* Borrowed resolver configuration, or null. */
    As3Program *program;              /* Working result owned by the public call. */
    As3BindSite *sites;                /* Scope information indexed by site ID. */
    As3BindSymbol *symbols;            /* Definition records indexed from one. */
    size_t *heads;                     /* Hash buckets holding symbol indices. */
    size_t bucket_count;               /* Power of two for bucket selection. */
    size_t symbol_count;               /* Number of used definition records. */
    int exhausted;                    /* Temporary storage allocation failed. */
} As3BindState;


/* EN: Return the site's cached normalized spelling, or null on allocation failure.
 * RU: Вернуть сохранённое нормализованное имя узла либо null при нехватке памяти. */
const char *as3_bind_name(As3BindState *state, size_t index);


/* EN: Join a package prefix and a simple name in an owned temporary string.
 * RU: Соединить префикс пакета и простое имя во временной строке с передачей владения. */
char *as3_bind_join(As3BindState *state, const char *prefix, size_t length, const char *name);


/* EN: Create one lookup result with optional target and via indices.
 * RU: Создать результат одного поиска с необязательными индексами target и via. */
As3Binding as3_bind_result(As3BindingKind kind, size_t target, size_t via);


/* EN: Find name in an exact scope and namespace. Use as_scope to classify captures.
 * RU: Найти имя в заданных области и пространстве имён. as_scope задаёт захваты. */
As3Binding as3_bind_lookup(const As3BindState *state, size_t scope, size_t ns, const char *name, size_t as_scope);


/* EN: Resolve an exact package-qualified name against this source and the caller's catalog.
 * RU: Найти полное имя пакета в данном исходнике и во внешнем каталоге. */
As3Binding as3_bind_qualified(As3BindState *state, const char *name, size_t scope);


/* EN: Resolve the namespace visible under name at scope, or return an unresolved result.
 * RU: Найти видимое в области scope пространство имён name либо вернуть отсутствие привязки. */
As3Binding as3_bind_namespace(As3BindState *state, const char *name, size_t scope);


/* EN: Index the named import results before consuming them in scope lookup.
 * RU: Найти результаты именных импортов до их использования в областях. */
void as3_bind_imports(As3BindState *state);


/* EN: Bind ordinary names, qualified type names, imports and namespace directives.
 * RU: Связать простые имена, полные имена типов, импорты и директивы пространств имён. */
void as3_bind_references(As3BindState *state);
#endif

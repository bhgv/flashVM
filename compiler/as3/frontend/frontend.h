/* Copyright (c) 2026 bhgv
 * EN: Standalone C99 syntax, diagnostics and source tree API.
 * RU: Независимый API C99 для синтаксиса, диагностики и дерева исходника.
 */
#ifndef as3_FRONTEND_H
#define as3_FRONTEND_H
/* UTF-8 scanner units and the 2 MiB input bound require octets and >=32-bit int. */
#include <limits.h>

#if CHAR_BIT != 8 || INT_MAX < 2147483647
#error "This syntax frontend requires 8-bit bytes and at least 32-bit int"
#endif
#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C"
{
#endif
/* Caller-owned first-error result; copied fields contain no borrowed source pointers. */
typedef struct
{
    int code;          /* Parser error code; negative values identify host/limit failures. */
    int line;          /* Source line reported by the scanner for the first diagnostic. */
    int column;        /* Source column reported by the scanner for the first diagnostic. */
    long offset;       /* Source byte offset reported by the scanner. */
    char message[256]; /* Inline, terminated diagnostic text; no separate allocation. */
} As3Diagnostic;


/* Return 1 accepted / 0 rejected. Optional caller-owned diagnostic.
     * Input bytes/stream remain caller-owned. Sequential calls reset parser state;
     * serialize calls to this parser externally (not reentrant). */
int as3_check(const void *bytes, size_t size, As3Diagnostic *diagnostic);


int as3_read(FILE *input, As3Diagnostic *diagnostic);


/* EN: Declaration kinds recorded by Coco/R while reading one AS3 file.
 * RU: Виды деклараций, записываемых Coco/R при чтении файла AS3. */
typedef enum
{
    AS3_DECL_PACKAGE,   /* Named or anonymous package. */
    AS3_DECL_IMPORT,    /* Import of a class or wildcard. */
    AS3_DECL_CLASS,     /* Class with its body as lexical parent. */
    AS3_DECL_INTERFACE, /* Interface including its signatures. */
    AS3_DECL_FUNCTION,  /* Named function, method or accessor. */
    AS3_DECL_ASINC,     /* Named function with the asinc modifier. */
    AS3_DECL_VARIABLE,  /* One var/const binding. */
    AS3_DECL_NAMESPACE  /* Source namespace declaration. */
} As3DeclarationKind;

#define AS3_DECL_NO_PARENT ((size_t)-1) /* This declaration belongs to the translation unit. */


/* EN: Source ranges and parent index. All offsets are bytes into the original input.
 * RU: Диапазоны исходника и индекс родителя. Смещения заданы в байтах исходника. */
typedef struct
{
    As3DeclarationKind kind; /* Grammatical kind. */
    size_t parent;           /* Index in the same list, or AS3_DECL_NO_PARENT. */
    size_t begin;            /* Inclusive beginning at the declaration keyword or name. */
    size_t end;              /* Exclusive end after the last consumed token. */
    size_t name;             /* Inclusive name start, zero for anonymous package. */
    size_t name_size;        /* Counted spelling, zero for an anonymous package. */
} As3Declaration;


/* EN: Owned declaration tree in source order. Parent indices precede their children.
 * RU: Дерево деклараций в порядке исходника. Индексы родителей предшествуют детям. */
typedef struct
{
    As3Declaration *items; /* Owned allocation, released with as3_declarations_free. */
    size_t count;          /* Number of published declarations. */
} As3Declarations;


/* EN: Parse data and publish declarations into an empty out. On failure out is empty.
 * Borrow data only during the call. Serialize with as3_check and as3_read.
 * RU: Разобрать data и записать декларации в пустой out. При ошибке out пуст.
 * data заимствуется на время вызова. Вызовы с as3_check и as3_read последовательны. */
int as3_collect_declarations(const void *data, size_t size, As3Declarations *out, As3Diagnostic *diagnostic);


/* EN: Release the declarations and clear their owner, which may be null.
 * RU: Освободить декларации и очистить владельца, допускается null. */
void as3_declarations_free(As3Declarations *declarations);

#define AS3_SYNTAX_NONE ((size_t)-1) /* Missing parent, child or sibling. */


/* EN: Grammar nodes. The first eight kinds share the declaration collector's values.
 * RU: Узлы грамматики. Первые восемь видов совпадают со значениями видов деклараций. */
typedef enum
{
    AS3_NODE_PACKAGE = AS3_DECL_PACKAGE,      /* Package body. */
    AS3_NODE_IMPORT = AS3_DECL_IMPORT,        /* Class or wildcard import. */
    AS3_NODE_CLASS = AS3_DECL_CLASS,          /* Class and members. */
    AS3_NODE_INTERFACE = AS3_DECL_INTERFACE, /* Interface and signatures. */
    AS3_NODE_FUNCTION = AS3_DECL_FUNCTION,    /* Named function, method or accessor. */
    AS3_NODE_ASINC = AS3_DECL_ASINC,          /* Named task declaration. */
    AS3_NODE_VARIABLE = AS3_DECL_VARIABLE,    /* One declared binding. */
    AS3_NODE_NAMESPACE = AS3_DECL_NAMESPACE, /* Namespace declaration. */
    AS3_NODE_BLOCK,                          /* Items inside braces. */
    AS3_NODE_EMPTY,                          /* Empty statement. */
    AS3_NODE_LABEL,                          /* Label and labeled statement. */
    AS3_NODE_EXPRESSION_STATEMENT,           /* Expression with its terminator. */
    AS3_NODE_IF,                             /* Condition, true statement and optional else. */
    AS3_NODE_WHILE,                          /* Condition then body. */
    AS3_NODE_DO,                             /* Body then condition. */
    AS3_NODE_FOR,                            /* Classic for, for-in or for-each-in. */
    AS3_NODE_FOR_INITIALIZER,                /* Optional initial declaration or expression. */
    AS3_NODE_FOR_CONDITION,                  /* Optional classic condition. */
    AS3_NODE_FOR_UPDATE,                     /* Optional classic update. */
    AS3_NODE_FOR_ITERABLE,                   /* Expression after in. */
    AS3_NODE_SWITCH,                         /* Selector and ordered cases. */
    AS3_NODE_CASE,                           /* Case or default and its statements. */
    AS3_NODE_TRY,                            /* Protected block and its handlers. */
    AS3_NODE_CATCH,                          /* Named exception binding, type and handler. */
    AS3_NODE_FINALLY,                        /* Finally clause. */
    AS3_NODE_RETURN,                         /* Return with an optional value. */
    AS3_NODE_THROW,                          /* Throw with a value. */
    AS3_NODE_BREAK,                          /* Break with an optional label. */
    AS3_NODE_CONTINUE,                       /* Continue with an optional label. */
    AS3_NODE_WITH,                           /* Object expression then body. */
    AS3_NODE_USE_NAMESPACE,                  /* Lexical namespace directive. */
    AS3_NODE_DEFAULT_XML_NAMESPACE,          /* Default namespace expression. */
    AS3_NODE_INCLUDE,                        /* Source include directive. */
    AS3_NODE_CONFIG,                         /* Conditional compilation block. */
    AS3_NODE_METADATA,                       /* Metadata name and arguments. */
    AS3_NODE_MODIFIER,                       /* Built-in or custom declaration modifier. */
    AS3_NODE_ACCESSOR,                       /* A get or set method marker. */
    AS3_NODE_VARIABLE_GROUP,                 /* One var or const statement's bindings. */
    AS3_NODE_PARAMETER,                      /* Named parameter with optional type and default. */
    AS3_NODE_REST_PARAMETER,                 /* Rest parameter. */
    AS3_NODE_TYPE,                           /* Type annotation with possible type arguments. */
    AS3_NODE_BASE,                           /* extends name. */
    AS3_NODE_IMPLEMENTATION,                 /* One implements name. */
    AS3_NODE_QUALIFIED_NAME,                 /* Name made of one or more identifier parts. */
    AS3_NODE_IDENTIFIER_PART,                /* An identifier in a qualified name. */
    AS3_NODE_NAME,                           /* Name in expression position. */
    AS3_NODE_LITERAL,                        /* Primitive or regular expression literal. */
    AS3_NODE_XML,                            /* XML literal and its interpolated expressions. */
    AS3_NODE_SELECTOR,                       /* E4X attribute, property or computed selector. */
    AS3_NODE_GROUP,                          /* Parenthesized expression. */
    AS3_NODE_ARRAY,                          /* Array literal. */
    AS3_NODE_ARRAY_HOLE,                     /* Zero-width elision in an array literal. */
    AS3_NODE_VECTOR,                         /* Vector type and initializer. */
    AS3_NODE_OBJECT,                         /* Object literal. */
    AS3_NODE_PROPERTY,                       /* Object literal key and initializer. */
    AS3_NODE_CLOSURE,                        /* Function expression. */
    AS3_NODE_TASK,                           /* Inline block or function task. */
    AS3_NODE_SEQUENCE,                       /* Comma operator. */
    AS3_NODE_ASSIGNMENT,                     /* Assignment with two operands. */
    AS3_NODE_CONDITIONAL,                    /* Condition, true and false expressions. */
    AS3_NODE_BINARY,                         /* Binary operator with two operands. */
    AS3_NODE_PREFIX,                         /* Prefix operator and operand. */
    AS3_NODE_NEW,                            /* Constructor target and arguments or vector initializer. */
    AS3_NODE_POSTFIX,                        /* Postfix increment or decrement. */
    AS3_NODE_MEMBER,                         /* Receiver with a member, filter or type application. */
    AS3_NODE_SUBSCRIPT,                      /* Receiver and index. */
    AS3_NODE_CALL                            /* Callee and ordered arguments. */
} As3SyntaxKind;


/* EN: Offsets count bytes. Token range identifies the name, key or operator, if present.
 * RU: Смещения заданы в байтах. Диапазон токена указывает имя, ключ или оператор. */
typedef struct
{
    As3SyntaxKind kind;  /* Grammatical kind. */
    size_t parent;       /* Parent node index, or AS3_SYNTAX_NONE. */
    size_t first_child;  /* First child in source order, or AS3_SYNTAX_NONE. */
    size_t next_sibling; /* Next child or root in source order, or AS3_SYNTAX_NONE. */
    size_t begin;        /* Inclusive range start. */
    size_t end;          /* Exclusive range end. */
    size_t token;        /* Inclusive optional name or operator start. */
    size_t token_size;   /* Size in bytes, zero if absent. */
} As3SyntaxNode;


/* EN: Owned syntax nodes. Follow child and sibling indices to walk in source order.
 * RU: Владеет узлами. Индексы потомков и соседей задают обход в порядке исходника. */
typedef struct
{
    As3SyntaxNode *items; /* Owned allocation released with as3_syntax_free. */
    size_t count;         /* Number of published nodes. */
    size_t first_root;    /* First top-level node or AS3_SYNTAX_NONE. */
} As3SyntaxTree;


/* EN: Parse size UTF-8 bytes from data into empty out. Return 1 on success, otherwise
 * 0 with empty out and optional diagnostic. Serialize with the other parser calls.
 * RU: Разобрать size байтов UTF-8 из data в пустой out. Вернуть 1 при успехе, иначе
 * 0 с пустым out и необязательной диагностикой. Разборы выполняются последовательно. */
int as3_collect_syntax(const void *data, size_t size, As3SyntaxTree *out, As3Diagnostic *diagnostic);


/* EN: Release tree storage and clear the caller's tree, which may be null.
 * RU: Освободить память и очистить переданное дерево, допускается null. */
void as3_syntax_free(As3SyntaxTree *tree);


/* EN: Classify each name use after lexical and import lookup.
 * RU: Классифицировать обращение к имени после лексического поиска и поиска в импортах. */
typedef enum
{
    AS3_BINDING_NONE,        /* Node has no name binding to report. */
    AS3_BINDING_DECLARED,    /* Declaration introduces a named binding. */
    AS3_BINDING_LOCAL,       /* Reference to a declaration in this source. */
    AS3_BINDING_CAPTURE,     /* Reference to a local binding of an enclosing callable. */
    AS3_BINDING_EXTERNAL,    /* Definition supplied by the library resolver. */
    AS3_BINDING_RECEIVER,    /* this or super, with class site when available. */
    AS3_BINDING_DYNAMIC,     /* Receiver or with lookup must run at execution time. */
    AS3_BINDING_UNRESOLVED,  /* No definition was supplied for this name. */
    AS3_BINDING_AMBIGUOUS    /* More than one applicable definition. */
} As3BindingKind;


/* EN: Name result and lexical scope for one syntax tree node.
 * RU: Результат поиска имени и лексическая область одного узла дерева синтаксиса. */
typedef struct
{
    As3BindingKind kind; /* Classification of the node's name, if any. */
    size_t scope;        /* Enclosing scope node or AS3_SYNTAX_NONE for the file. */
    size_t target;       /* Definition syntax index, external ID or AS3_SYNTAX_NONE. */
    size_t via;          /* Import or namespace node used for lookup, if any. */
} As3Binding;


/* EN: Look up a normalized UTF-8 qualified name borrowed for this call. Return
 * 1 with an ID other than AS3_SYNTAX_NONE, or 0 for an absent definition.
 * RU: Найти нормализованное полное имя UTF-8, заимствованное на время вызова.
 * Вернуть 1 с ID кроме AS3_SYNTAX_NONE либо 0, если определения нет. */
typedef int (*As3ResolveExternal)(void *user, const char *qualified_name, size_t *definition);


/* EN: Optional external definition resolver for this compilation.
 * RU: Необязательный поиск внешних определений для этой компиляции. */
typedef struct
{
    As3ResolveExternal resolve; /* Caller callback, or null for source-only lookup. */
    void *user;                 /* Borrowed argument forwarded to resolve. */
} As3BindingOptions;


/* EN: Own a parsed unit and one binding record for each syntax node.
 * RU: Владеет разобранной единицей и одной записью привязки для каждого узла. */
typedef struct
{
    As3SyntaxTree syntax;  /* Owned syntax tree. */
    As3Binding *bindings;  /* Owned array indexed by syntax node. */
} As3Program;


/* EN: Parse data and bind names into empty out, optionally resolving external names
 * through options. Return 1 with the result, or 0 with empty out and optional
 * diagnostic. Serialize with the other parser calls. Unresolved names are recorded.
 * RU: Разобрать data и связать имена в пустом out, при необходимости используя
 * options для внешних имён. Вернуть 1 с результатом либо 0 с пустым out и
 * необязательной диагностикой. Разборы последовательны. Неразрешённые имена записываются. */
int as3_bind_program(const void *data, size_t size, const As3BindingOptions *options,
                     As3Program *out, As3Diagnostic *diagnostic);


/* EN: Release the syntax and binding arrays and clear the caller's program, or accept null.
 * RU: Освободить дерево и массив привязок и очистить программу, допускается null. */
void as3_program_free(As3Program *program);
#ifdef __cplusplus
}
#endif
#endif

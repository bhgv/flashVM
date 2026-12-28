/* Copyright (c) 2026 bhgv
 * EN: Inspect and link an in-memory library built for Flash Player 9.
 * RU: Читать и связывать библиотеку Flash Player 9 из памяти.
 */
#ifndef SWL_SWC_H
#define SWL_SWC_H
#include "swl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Public script definition. Text slices borrow the decoded library movie.
 * RU: Публичное объявление скрипта. Строки заимствуются из распакованного фильма. */
typedef struct
{
    const unsigned char *package; /* Counted namespace URI, empty for root. */
    const unsigned char *name;    /* Counted local name. / Локальное имя. */
    size_t package_size;          /* Namespace URI length in bytes. */
    size_t name_size;             /* Local name length in bytes. */
    unsigned parameters;         /* Declared Number formals, including defaults. */
    unsigned optional_parameters;/* Trailing formals with default values. */
    int variadic;                 /* Accept additional values in a rest array. */
    int number_function;          /* Number result and all parameters Number. */
    int class_definition;         /* Script class trait, including interfaces. / Член класса либо интерфейса. */
    size_t block_index;           /* Owning lazy ABC block. / Блок ABC этого скрипта. */
} SwlSwcDefinition;

/* EN: Owned library whose blocks and definition names borrow storage.
 * RU: Библиотека владеет памятью для ABC и имён объявлений. */
typedef struct
{
    unsigned char *storage;         /* Owned decoded SWF body. / Тело SWF. */
    size_t storage_size;             /* Decoded bytes in storage. / Длина тела. */
    SwlAbcBlock *blocks;             /* Lazy blocks in original order. */
    size_t block_count;
    SwlSwcDefinition *definitions;  /* Public definitions in script order. */
    size_t definition_count;
    int has_resources;               /* Retained dictionary tags or symbol bindings. */
    unsigned char *retained;         /* Owned flags for blocks with nonpublic traits. / Флаги закрытых ABC. */
} SwlSwc;

/* EN: Borrow one public QName from the archive. A null name denotes the wildcard type.
 * RU: Заимствовать открытое QName из архива. Пустое имя обозначает тип *. */
typedef struct
{
    const unsigned char *package; /* Counted namespace. / Пространство имён. */
    const unsigned char *name;    /* Counted name. / Имя. */
    size_t package_size;         /* Bytes in package. / Длина пространства. */
    size_t name_size;            /* Bytes in name. / Длина имени. */
} SwlSwcQName;

typedef enum
{
    SWL_SWC_SLOT,   /* Writable field. / Поле. */
    SWL_SWC_CONST,  /* Read-only field. / Константа. */
    SWL_SWC_METHOD, /* Instance method. / Метод. */
    SWL_SWC_GET,    /* Getter. / Геттер. */
    SWL_SWC_SET     /* Setter. / Сеттер. */
} SwlSwcMemberKind;

/* EN: View one instance member during the visitor. QName bytes belong to the archive.
 * RU: Представление члена на время обхода. Байты QName принадлежат архиву. */
typedef struct
{
    SwlSwcQName name;                 /* Local instance name. / Имя члена. */
    SwlSwcQName type;                 /* Field type or method result. / Тип поля или результата. */
    const SwlSwcQName *formals;       /* Callback-scoped parameter types. / Типы параметров. */
    unsigned parameters;             /* Positional parameter count. / Число параметров. */
    unsigned optional_parameters;    /* Count of defaulted parameters. / Число умолчаний. */
    int variadic;                     /* Accepts a rest array. / Есть rest. */
    int final_member;                 /* Method cannot be overridden. / Метод final. */
    int protected_member;             /* Uses the class protected namespace. / Член protected. */
    SwlSwcMemberKind kind;            /* Member shape. / Вид члена. */
} SwlSwcMember;

#define SWL_SWC_INTERFACE_LIMIT 32U /* Maximum reported direct edges. / Предел прямых интерфейсов. */


/* EN: Constructor, base and interface facts from the matching ABC instance.
 * RU: Параметры конструктора и сведения о базе из записи ABC. */
typedef struct
{
    SwlSwcQName base;                 /* Borrowed superclass name. / Имя базового класса. */
    const unsigned char *protected_uri; /* Borrowed protected URI or NULL. / URI protected или NULL. */
    size_t protected_size;            /* Protected URI length in bytes. / Длина URI в байтах. */
    unsigned parameters;             /* Constructor parameter count. / Число параметров конструктора. */
    unsigned optional_parameters;    /* Trailing constructor defaults. / Умолчания конструктора. */
    int variadic;                     /* Constructor has a rest array. / У конструктора есть rest. */
    int final_class;                  /* Class disallows subclasses. / Класс final. */
    int interface_type;               /* Interface definition. / Объявление интерфейса. */
    unsigned interface_count;         /* Direct interfaces. / Число прямых интерфейсов. */
    SwlSwcQName interfaces[SWL_SWC_INTERFACE_LIMIT]; /* Borrowed direct names. / Имена интерфейсов. */
} SwlSwcClass;

/* EN: Observe a borrowed public or protected instance trait. Zero aborts the scan.
 * RU: Принять заимствованный открытый или защищённый член. Ноль останавливает обход. */
typedef int (*SwlSwcMemberVisitor)(void *user, const SwlSwcMember *member);

/* EN: Inspect an indexed class without retaining scanner memory. The visitor is optional.
 * RU: Прочитать класс из индекса. Временная память не сохраняется. Обход необязателен. */
int swl_swc_class(const SwlSwc *library, const SwlSwcDefinition *definition, SwlSwcClass *output,
    SwlSwcMemberVisitor visitor, void *user);

/* EN: Read a borrowed ZIP with one Player 9 library.swf. Initialize
 * an empty output; on failure it stays empty and error may receive a message.
 * No disk I/O. See ../swl_read_swc.md.
 * RU: Прочитать ZIP с единственным library.swf для Player 9.
 * Принять пустой output. При ошибке он пуст, в error возможна диагностика.
 * Файлы не открываются. См. ../swl_read_swc.ru.md. */
int swl_read_swc(const unsigned char *data, size_t size, SwlSwc *output, char *error, size_t capacity);

/* EN: Release owned storage and zero the object. See ../swl_dispose_swc.md.
 * RU: Освободить память и обнулить объект. См. ../swl_dispose_swc.ru.md. */
void swl_dispose_swc(SwlSwc *library);

/* EN: Borrow source and library inputs for a linked SWF 9 project.
 * RU: Заимствовать исходный код и библиотеки проекта SWF 9. */
typedef struct
{
    const SwlAbcBlock *blocks;       /* Authored ABC blocks in caller link order. */
    size_t block_count;              /* Number of authored blocks. / Число блоков. */
    const SwlSwc *libraries;         /* Open SWCs to prepend, in project order. */
    size_t library_count;            /* Number of initialized SWCs. / Число SWC. */
    const char *document_class;      /* Optional root class QName. / Класс корня. */
    const void *scene;               /* Optional counted SWLP1 timeline. / План. */
    size_t scene_size;               /* Exact scene plan length. / Длина плана. */
} SwlAbcProject;

/* EN: Link library ABC and relocate shared dictionary IDs. Borrow all sources.
 * RU: Связать ABC библиотек и перенумеровать символы. Входы заимствуются. */
int swl_link_swc_project(const SwlOptions *options, const SwlAbcProject *project, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity);

/* EN: Link reachable lazy blocks using fixed ABC names and resource roots.
 * Reflective or computed lookups preserve all blocks. Borrow all sources.
 * RU: Связать достижимые блоки ABC по фиксированным именам и ресурсам.
 * При рефлексии или вычисляемом поиске сохранить все блоки. Входы заимствуются. */
int swl_link_swc_reachable(const SwlOptions *options, const SwlAbcProject *project, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity);

/* EN: Exact output version for whole/reachable projects. The imported SWCs
 * still use the existing Player 9 reader. Arguments and ownership are unchanged.
 * RU: Точная версия вывода для полных/достижимых проектов. Входные SWC
 * по-прежнему читаются парсером Player 9. Аргументы и владение неизменны. */
int swl_link_swc_project_ex(const SwlOptions *options, const SwlAbcProject *project,
    unsigned swf_version, SwlAbcEncoding encoding, SwlWriter writer, void *user,
    char *error, size_t capacity);
int swl_link_swc_reachable_ex(const SwlOptions *options, const SwlAbcProject *project,
    unsigned swf_version, SwlAbcEncoding encoding, SwlWriter writer, void *user,
    char *error, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif

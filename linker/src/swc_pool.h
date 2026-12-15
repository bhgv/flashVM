/* Copyright (c) 2026 bhgv
 * EN: Share the bounded ABC constant-pool reader between SWC indexing and selection.
 * RU: Использовать общий ограниченный читатель пула ABC для индекса и отбора SWC.
 */
#ifndef SWL_SWC_POOL_H
#define SWL_SWC_POOL_H
#include "swc_internal.h"

typedef struct
{
    const unsigned char *data; /* Borrowed constant bytes. / Байты константы. */
    size_t size;              /* Exact slice length. / Длина среза. */
} Slice;

/* EN: Report one borrowed package name. / RU: Сообщить заимствованное имя пакета. */
typedef void (*SwlAbcReference)(void *user, Slice package, Slice local);

typedef struct
{
    uint32_t scope; /* Package URI string index plus one, or zero. */
    uint32_t local; /* Constant-pool local name index. / Индекс имени. */
    uint32_t contract; /* Ordinary namespace URI index plus one, or zero. */
    uint32_t type_scope; /* Singleton package set for a type reference. */
    uint32_t namespace_index; /* Exact pool index of a QName namespace. */
} Name;

typedef struct
{
    unsigned parameters; /* Positional parameter count. / Число параметров. */
    unsigned optional;   /* Trailing defaults. / Параметры со значениями по умолчанию. */
    int variadic;        /* Rest array. / Остальные аргументы в массиве. */
    int number_function; /* Number formals and result. / Сигнатура Number. */
} Signature;

typedef struct
{
    const unsigned char *at; /* Current cursor in the counted ABC. / Курсор в ABC. */
    const unsigned char *end; /* End of the borrowed ABC. / Конец ABC. */
    int failed;
    Slice *strings;
    uint32_t *packages; /* Package URI string index plus one, or zero. */
    uint32_t *contract_names; /* Ordinary namespace URI indices in a class scan. */
    uint32_t *protected_names; /* Protected namespace URI indices in a class scan. */
    uint32_t *reference_packages; /* Public and internal candidates. / Открытые и внутренние имена. */
    Slice *namespace_sets; /* Bounded encoded indices per set. / Срезы индексов наборов. */
    Name *names;
    Signature *methods;
    const unsigned char **method_types; /* Optional borrowed type sequences. / Последовательности типов. */
    unsigned char *excluded; /* ExcludeClass metadata markers. */
    size_t string_count, package_count, name_count, method_count, metadata_count; /* Table lengths. */
    const char *root;        /* Optional exact qualified SWF root name. */
    int wrapper; /* The block is an excluded packaging root. / Служебный класс. */
    size_t set_count; /* Number of namespace set indices. / Число индексов наборов. */
    SwlAbcReference reference; /* Optional visitor for named dependencies. / Обход зависимостей. */
    void *user; /* Borrowed visitor state. / Состояние обхода. */
    size_t reference_budget; /* Remaining lookups across namespace sets. / Остаток попыток поиска. */
    int opaque; /* Computed names can require other scripts. / Вычисляемые имена. */
    int keep_block; /* Script owns nonpublic definitions. / В скрипте есть закрытые объявления. */
    int class_scan; /* Resolve singleton type names while scanning a requested instance. */
    size_t block_index; /* Compacted index of the scanned lazy block. / Индекс блока ABC. */
    SwlSwcMemberVisitor member; /* Optional current instance visitor. / Обход членов. */
    void *member_user; /* Borrowed instance visitor state. / Состояние обхода членов. */
} Reader;

/* EN: Return count borrowed bytes or latch exhaustion. / RU: Прочитать count байтов либо отметить конец. */
const unsigned char *swl_abc_take(Reader *reader, size_t count);

/* EN: Read a byte from reader. / RU: Прочитать байт из reader. */
unsigned swl_abc_byte(Reader *reader);

/* EN: Read a variable-width index. / RU: Прочитать индекс переменной длины. */
uint32_t swl_abc_u30(Reader *reader);

/* EN: Bound a table by width, ignoring the implicit pool entry if pool is set.
 * RU: Ограничить таблицу размером width, исключая неявную запись при pool. */
size_t swl_abc_records(Reader *reader, size_t width, int pool);

/* EN: Consume count variable-width indices. / RU: Прочитать count индексов. */
void swl_abc_skip_indices(Reader *reader, size_t count);

/* EN: Read the pools and retain table slices until disposal.
 * RU: Прочитать пулы и сохранить срезы таблиц до освобождения. */
int swl_abc_read_pools(Reader *reader);


/* EN: Borrow the exact public QName or the wildcard at index zero.
 * RU: Заимствовать открытое QName либо звёздочку по нулевому индексу. */
int swl_abc_qname(const Reader *reader, uint32_t index, SwlSwcQName *result);


/* EN: Read the direct interface names of the selected instance into output.
 * RU: Прочитать имена прямых интерфейсов выбранного экземпляра в output. */
int swl_abc_interfaces(Reader *reader, SwlSwcClass *output);

/* EN: Release temporary constant-pool tables. / RU: Освободить таблицы пула. */
void swl_abc_dispose_pools(Reader *reader);

/* EN: Visit package references in a borrowed ABC; zero requires whole-archive linkage.
 * RU: Обойти имена пакетов в ABC. Ноль требует связывания архива целиком. */
int swl_abc_references(const SwlAbcBlock *block, SwlAbcReference reference, void *user);
#endif

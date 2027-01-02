/* Copyright (c) 2026 bhgv
 * EN: Copy loaded module metadata for a debugger. Retain only native symbol bytes.
 * RU: Копировать метаданные загруженных модулей для отладки. Хранить только байты символов.
 */
#include "lib9.h"
#include "interp.h"
#include "internal.h"
#include "symbols.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEBUG_MODULES 64 /* Number of file-backed module paths kept per VM incarnation. */
#define DEBUG_SYMBOL_BYTES (8U * 1024U * 1024U) /* Total owned in-memory .bs symbol bytes. */
#define DEBUG_SYMBOL_PAGE 1024U /* Raw bytes returned per catalog-sbl command. */


/* EN: Native catalog record. Under catalog_lock, no field refers to a guest heap.
 * RU: Нативная запись каталога. Под catalog_lock поля не ссылаются на кучу гостя. */
typedef struct DebugModule
{
    char key[33];                  /* Private local session key, empty for an external catalog entry. */
    char path[DVM_DIAG_PATH_BYTES]; /* Copy of the exact load path. */
    char name[DVM_DIAG_NAME_BYTES]; /* Copy of the implements name. */
    char files[2048];               /* Semicolon-separated hex source paths from embedded symbols. */
    int instructions;               /* Logical Dis PC extent. */
    unsigned long revision;         /* Exact revision of the embedded byte stream. */
    unsigned char *symbols;         /* Owned compiler output, if retained within the budget. */
    size_t size;                     /* Size of symbols in bytes. */
} DebugModule;

static pthread_mutex_t catalog_lock = PTHREAD_MUTEX_INITIALIZER; /* Serializes copied records only. */
static DebugModule catalog[DEBUG_MODULES]; /* Retained metadata independent of module lifetime. */
static unsigned module_count; /* Active prefix protected by catalog_lock. */
static unsigned long version; /* Atomically published for cheap status checks. */
static size_t symbol_bytes;   /* Owned bytes under catalog_lock. */
static int partial;          /* Module or embedded symbol budget exhausted. */


/* EN: Publish the new revision under catalog_lock, without writing the event stream inside it.
 * RU: Опубликовать новую версию под catalog_lock без записи в поток событий под блокировкой. */
static unsigned long changed(void)
{
    return __atomic_add_fetch(&version, 1, __ATOMIC_RELEASE);
}


/* EN: Publish the borrowed module and optional bytes; previous selects the root's existing row.
 * RU: Опубликовать модуль и байты. previous выбирает прежнюю строку корня. */
static void publish_module(const char *key, const char *previous, const Module *module,
                           unsigned char **symbols, size_t size)
{
    if ((!key && !dvm_debug_enabled) || !module || module == H || !module->path || !module->name ||
        !module->path[0] || module->path[0] == '$' || module->nprog <= 0)
    {
        return;
    }
    if (strlen(module->path) >= DVM_DIAG_PATH_BYTES || strlen(module->name) >= DVM_DIAG_NAME_BYTES)
    {
        return;
    }
    pthread_mutex_lock(&catalog_lock);
    unsigned index = 0;
    const char *identity = key ? key : "";
    while (index < module_count)
    {
        const DebugModule *entry = catalog + index;
        if (!strcmp(entry->key, identity) && (!strcmp(entry->path, module->path) ||
            (previous && !strcmp(entry->path, previous))))
        {
            break;
        }
        ++index;
    }
    if (index == DEBUG_MODULES)
    {
        int announce = !partial;
        partial = 1;
        if (announce)
        {
            changed();
        }
        pthread_mutex_unlock(&catalog_lock);
        if (announce)
        {
            dvm_debug_notice_key(key);
        }
        return;
    }
    DebugModule *entry = catalog + index;
    int embedded = symbols && *symbols && size;
    if (index < module_count && !strcmp(entry->path, module->path) && entry->instructions == module->nprog &&
        !strcmp(entry->name, module->name) &&
        (!embedded || (entry->size == size && !memcmp(entry->symbols, *symbols, size))))
    {
        pthread_mutex_unlock(&catalog_lock);
        return;
    }
    if (index == module_count)
    {
        ++module_count;
    }
    symbol_bytes -= entry->size;
    free(entry->symbols);
    memset(entry, 0, sizeof(*entry));
    if (key)
    {
        memcpy(entry->key, key, sizeof(entry->key));
    }
    strcpy(entry->path, module->path);
    strcpy(entry->name, module->name);
    entry->instructions = module->nprog;
    if (embedded)
    {
        dvm_script_symbol_files(dvm_debug_module_symbols(module), entry->files, sizeof(entry->files));
        if (size <= DEBUG_SYMBOL_BYTES - symbol_bytes)
        {
            entry->symbols = *symbols;
            *symbols = NULL;
            entry->size = size;
            symbol_bytes += size;
        }
        else
        {
            partial = 1;
        }
    }
    entry->revision = changed();
    pthread_mutex_unlock(&catalog_lock);
    dvm_debug_notice_key(key);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_local_module(const char *key, const Module *module, unsigned char **symbols, size_t size)
{
    publish_module(key, NULL, module, symbols, size);
}


/* EN/RU: See internal.h. / См. internal.h. */
void dvm_debug_catalog_replace(const char *previous, const Module *module, unsigned char **symbols, size_t size)
{
    publish_module(NULL, previous, module, symbols, size);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_loaded_module(const Module *module, unsigned char **symbols, size_t size)
{
    dvm_debug_local_module(NULL, module, symbols, size);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_local_module_drop(const char *key)
{
    pthread_mutex_lock(&catalog_lock);
    for (unsigned index = 0; index < module_count;)
    {
        DebugModule *entry = catalog + index;
        if (strcmp(entry->key, key))
        {
            ++index;
            continue;
        }
        symbol_bytes -= entry->size;
        free(entry->symbols);
        memmove(entry, entry + 1, (--module_count - index) * sizeof(*entry));
        memset(catalog + module_count, 0, sizeof(*entry));
        changed();
    }
    pthread_mutex_unlock(&catalog_lock);
}


/* EN: Read one bounded embedded symbol page for the requested entry revision and offset.
 * RU: Прочитать ограниченную страницу встроенных символов заданной версии и смещения. */
static void symbol_page(const DebugModule *entry, const char *suffix, char *output, size_t capacity)
{
    if (suffix[0] != ' ' || suffix[1] < '0' || suffix[1] > '9')
    {
        return;
    }
    char *end;
    errno = 0;
    unsigned long expected = strtoul(suffix + 1, &end, 10);
    if (errno || expected != entry->revision || *end != ' ' || end[1] < '0' || end[1] > '9')
    {
        return;
    }
    unsigned long offset = strtoul(end + 1, &end, 10);
    if (errno || *end || offset >= entry->size)
    {
        return;
    }
    size_t count = entry->size - offset;
    if (count > DEBUG_SYMBOL_PAGE)
    {
        count = DEBUG_SYMBOL_PAGE;
    }
    char hex[DEBUG_SYMBOL_PAGE * 2 + 1];
    dvm_script_bytes_hex(hex, entry->symbols + offset, count);
    snprintf(output, capacity, "{\"ok\":true,\"offset\":%lu,\"hex\":\"%s\"}\n", offset, hex);
}


/* EN/RU: See internal.h. / См. internal.h. */
void dvm_debug_catalog(const char *key, int index, const char *suffix, int bytes, char *output, size_t capacity)
{
    pthread_mutex_lock(&catalog_lock);
    unsigned count = 0;
    const DebugModule *entry = NULL;
    for (unsigned slot = 0; slot < module_count; slot++)
    {
        const DebugModule *candidate = catalog + slot;
        if (!key || !strcmp(candidate->key, key))
        {
            if (++count == (unsigned)index)
            {
                entry = candidate;
            }
        }
    }
    if (!bytes && !*suffix && index == 0)
    {
        snprintf(output, capacity, "{\"ok\":true,\"version\":%lu,\"count\":%u,\"partial\":%s}\n",
            dvm_debug_catalog_version(), count, !key && partial ? "true" : "false");
    }
    else if (entry)
    {
        if (bytes)
        {
            symbol_page(entry, suffix, output, capacity);
        }
        else if (!*suffix)
        {
            char path[DVM_DIAG_PATH_BYTES * 2 + 1];
            char name[DVM_DIAG_NAME_BYTES * 2 + 1];
            dvm_script_symbol_hex(path, sizeof(path), entry->path);
            dvm_script_symbol_hex(name, sizeof(name), entry->name);
            snprintf(output, capacity, "{\"ok\":true,\"pathhex\":\"%s\",\"namehex\":\"%s\",\"instructions\":%d,"
                "\"revision\":%lu,\"size\":%zu,\"files\":\"%s\"}\n", path, name, entry->instructions,
                entry->revision, entry->size, entry->files);
        }
    }
    pthread_mutex_unlock(&catalog_lock);
}


/* EN: Read the published catalog revision without borrowing a record.
 * RU: Прочитать опубликованную версию каталога без заимствования записи. */
unsigned long dvm_debug_catalog_version(void)
{
    return __atomic_load_n(&version, __ATOMIC_ACQUIRE);
}


/* EN: Dispose copied catalog data under catalog_lock or after every user joins.
 * RU: Освободить копию каталога под catalog_lock либо после join всех пользователей. */
static void discard_rows(void)
{
    for (unsigned index = 0; index < module_count; ++index)
    {
        free(catalog[index].symbols);
    }
    memset(catalog, 0, sizeof(catalog));
    module_count = 0;
    symbol_bytes = 0;
    partial = 0;
}


/* EN: Dispose native symbol bytes after owners and transport workers retire.
 * RU: Освободить нативные байты символов после завершения задач и транспорта. */
void dvm_debug_catalog_clear(void)
{
    discard_rows();
    __atomic_store_n(&version, 0, __ATOMIC_RELEASE);
}

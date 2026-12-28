/* Copyright (c) 2026 bhgv
 * EN: Resolve packaged AS3 dependencies through the build's captured Dis namespace.
 * RU: Находить исходники пакетов AS3 через снимок пространства имён Dis.
 */
#include "../../fir/v1/include/fir.h"
#include "../../fir/v1/include/fir_abc_project.h"

typedef struct
{
    DVM_Namespace *namespace;        /* Borrowed namespace copy. / Копия пространства. */
    const char *entry_path;           /* Borrowed canonical path. / Канонический путь. */
    DvmCompilerSource inputs[DVM_AS3_MAX_UNITS]; /* Owned discovered snapshots. / Найденные снимки. */
    size_t count;                    /* Number of owned entries. / Число найденных записей. */
} As3Namespace;


/* EN: Map dotted identifier segments to a relative package path.
 * RU: Перевести сегменты полного идентификатора в относительный путь пакета. */
static int as3_qualified_path(char *path, const char *name)
{
    int start = 1;
    for (size_t i = 0; name[i]; ++i)
    {
        const char ch = name[i];
        if (ch == '.' && !start)
        {
            path[i] = '/';
            start = 1;
        }
        else if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_' || ch == '$' ||
                (!start && ch >= '0' && ch <= '9'))
        {
            path[i] = ch;
            start = 0;
        }
        else
        {
            return 0;
        }
    }
    path[strlen(name)] = 0;
    return !start;
}


/* EN: Strip a matching package suffix from the canonical entry directory.
 * RU: Удалить совпадающий суффикс пакета из канонического каталога входа. */
static size_t as3_source_root(const char *path, const char *entry)
{
    const size_t directory = (size_t)(strrchr(path, '/') - path) + 1U;
    const char *dot = strrchr(entry, '.');
    char package[FIR_TEXT];
    if (dot && directory > (size_t)(dot - entry) + 1U && as3_qualified_path(package, entry))
    {
        const size_t count = (size_t)(dot - entry);
        const size_t start = directory - count - 1U;
        if (path[start - 1] == '/' && !memcmp(path + start, package, count))
        {
            return start;
        }
    }
    return directory;
}


/* EN: Read a packaged file with the frontend idle and leave the data pinned
 * for the compiler. Prefer .as3, then try .as only after absence.
 * RU: Прочитать файл пакета при свободном фронтенде и удержать данные
 * для компилятора. После отсутствующего .as3 проверить .as. */
static int resolve_as3_source(void *user, const char *entry, const char *name, DvmAs3Input *source)
{
    As3Namespace *lookup = user;
    const size_t directory = as3_source_root(lookup->entry_path, entry);
    const size_t length = strlen(name);
    char path[DVM_NS_PATH_LIMIT];
    if (length >= FIR_TEXT || directory + length + sizeof(".as3") > sizeof(path) ||
        !as3_qualified_path(path + directory, name) || lookup->count >= DVM_AS3_MAX_UNITS)
    {
        return 0;
    }
    memcpy(path, lookup->entry_path, directory);
    strcpy(path + directory + length, ".as3");
    unsigned char *bytes = NULL;
    size_t size = 0;
    pthread_mutex_unlock(&engine);
    int result = dvm_compiler_source_read(lookup->namespace, path, 0, FIR_ABC_SOURCE_BYTES + 1U, &bytes, &size);
    if (!result)
    {
        strcpy(path + directory + length, ".as");
        result = dvm_compiler_source_read(lookup->namespace, path, 0, FIR_ABC_SOURCE_BYTES + 1U, &bytes, &size);
    }
    pthread_mutex_lock(&engine);
    if (result > 0)
    {
        DvmCompilerSource *saved = &lookup->inputs[lookup->count];
        saved->path = strdup(path);
        if (!saved->path)
        {
            free(bytes);
            return -1;
        }
        saved->data = bytes;
        saved->size = size;
        ++lookup->count;
        source->path = saved->path;
        source->data = saved->data;
        source->size = saved->size;
    }
    return result;
}


/* EN: Compile against copied inputs and retire namespace snapshots afterwards.
 * RU: Собрать на копиях входов и затем освободить снимки из пространства имён. */
static void compile_as3_sources(DVM_Namespace *group, const DvmAs3Input *units, size_t count,
    int optimize, int debug, const As3Target *target, DvmCompileOutput *output)
{
    As3Namespace lookup = {0};
    lookup.namespace = group;
    lookup.entry_path = units[0].path;
    if (target)
    {
        dvm_compile_as3_project_sources_ex(units, count, optimize, debug,
            (unsigned)target->version, (DvmAs3Encoding)target->encoding,
            group ? resolve_as3_source : NULL, &lookup, output);
    }
    else
    {
        dvm_compile_as3_project_sources(units, count, optimize, debug,
            group ? resolve_as3_source : NULL, &lookup, output);
    }
    for (size_t i = 0; i < lookup.count; ++i)
    {
        free(lookup.inputs[i].path);
        free(lookup.inputs[i].data);
    }
}

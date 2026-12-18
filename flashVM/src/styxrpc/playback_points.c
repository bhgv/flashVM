/* Copyright (c) 2026 bhgv
 * EN: Resolve paired source coordinates in SWD and native AS3 catalogs.
 * RU: Разрешать координаты парного отладчика в картах SWD и нативного AS3.
 */
#include "playback_internal.h"
#include "flashvm/source_debug.h"
#include "../core/source_debug_constants.h"
#include <string.h>


/* EN: Decode one lowercase ASCII hexadecimal digit.
 * RU: Декодировать одну строчную шестнадцатеричную цифру ASCII. */
static int source_digit(char digit)
{
    if (digit >= '0' && digit <= '9')
    {
        return digit - '0';
    }
    if (digit >= 'a' && digit <= 'f')
    {
        return digit - 'a' + 10;
    }
    return -1;
}


/* EN: Compare SWD labels across host path styles without opening any file.
 * RU: Сопоставить метки SWD с разными разделителями без открытия файла. */
static char source_separator(char byte)
{
    return byte == '\\' ? '/' : byte;
}


/* EN: Ignore the VFS root marker when comparing an authored relative name.
 * RU: Игнорировать корневой разделитель VFS при сравнении относительного имени. */
static int source_equal(const char *left, size_t left_size, const char *right, size_t right_size)
{
    size_t i;
    while (left_size && source_separator(*left) == '/')
    {
        ++left;
        --left_size;
    }
    while (right_size && source_separator(*right) == '/')
    {
        ++right;
        --right_size;
    }
    if (left_size != right_size)
    {
        return 0;
    }
    for (i = 0; i < left_size; ++i)
    {
        if (source_separator(left[i]) != source_separator(right[i]))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Find the last component of a counted path using either separator.
 * RU: Найти последний компонент пути с любым из разделителей. */
static size_t source_basename(const char *name, size_t size)
{
    while (size && source_separator(name[size - 1]) != '/')
    {
        --size;
    }
    return size;
}


/* EN: Bind an exact path, or a unique basename when author and workspace roots differ.
 * RU: Связать точный путь или единственное имя при разных корнях автора и рабочего стола. */
static int source_breakpoint(FVM_StyxRpcPlayback *playback, const char *bytes, size_t size, unsigned long line, int enabled,
    const char *expression, size_t expression_size)
{
    FVM_Context *context = playback->context;
    char path[FVM_DEBUG_SOURCE_MAX];
    size_t i, length, base, modules, exact_count = 0, basename_count = 0;
    const size_t prefix = sizeof(FVM_SWD_QUALIFIED_PREFIX) - 1;
    unsigned long exact = 0, basename = 0;
    if (!line || size < 3 || bytes[0] != ' ' || (size - 1) % 2 ||
        (size - 1) / 2 > sizeof(path))
    {
        return 0;
    }
    length = (size - 1) / 2;
    for (i = 0; i < length; ++i)
    {
        int high = source_digit(bytes[2 * i + 1]);
        int low = source_digit(bytes[2 * i + 2]);
        if (high < 0 || low < 0 || (!high && !low))
        {
            return 0;
        }
        path[i] = (char)(high * 16 + low);
    }
    if (playback->abc.count)
    {
        const char *target = NULL;
        for (i = 0; i < playback->abc.count; ++i)
        {
            const char *name = playback->abc.units[i].path;
            if (source_equal(path, length, name, strlen(name)))
            {
                if (target)
                {
                    return 0;
                }
                target = i ? name : FVM_ABC_IDE_SOURCE;
            }
        }
        return target && (expression ?
            fvm_debug_set_abc_source_condition(context, target, line, expression, expression_size) :
            fvm_debug_set_abc_source_breakpoint(context, target, line, enabled)) == FVM_OK;
    }
    if (fvm_debug_source_count(context, &modules) != FVM_OK)
    {
        return 0;
    }
    base = source_basename(path, length);
    if (base == length)
    {
        return 0;
    }
    for (i = 0; i < modules; ++i)
    {
        const char *name, *text;
        size_t name_size, text_size, name_base;
        unsigned long module;
        if (fvm_debug_source_at(context, i, &module, &name, &name_size, &text, &text_size) != FVM_OK)
        {
            return 0;
        }
        if (source_equal(path, length, name, name_size))
        {
            exact = module;
            ++exact_count;
        }
        name_base = source_basename(name, name_size);
        if ((name_size < prefix || memcmp(name, FVM_SWD_QUALIFIED_PREFIX, prefix)) &&
            length - base == name_size - name_base &&
            !memcmp(path + base, name + name_base, length - base))
        {
            basename = module;
            ++basename_count;
        }
    }
    if (exact_count == 1 || (!exact_count && basename_count == 1))
    {
        unsigned long module = exact_count ? exact : basename;
        return (expression ? fvm_debug_set_source_condition(context, module, line, expression,
            expression_size) : fvm_debug_set_source_breakpoint(context, module, line, enabled)) == FVM_OK;
    }
    return 0;
}


/* EN: Decode the condition separately so authored source labels remain unchanged.
 * RU: Декодировать условие отдельно от исходного имени скрипта. */
int fvm_styxrpc_conditional_point(FVM_StyxRpcPlayback *playback, const char *bytes, size_t size, unsigned long line)
{
    char expression[FVM_DEBUG_CONDITION_MAX];
    const char *separator = size > 1 ? memchr(bytes + 1, ' ', size - 1) : NULL;
    size_t i, length;
    if (!separator)
    {
        return 0;
    }
    length = size - (size_t)(separator + 1 - bytes);
    if (!length || (length & 1U) || length / 2 > sizeof(expression))
    {
        return 0;
    }
    for (i = 0; i < length; i += 2)
    {
        int high = source_digit(separator[i + 1]);
        int low = source_digit(separator[i + 2]);
        if (high < 0 || low < 0)
        {
            return 0;
        }
        expression[i / 2] = (char)(high * 16 + low);
    }
    return source_breakpoint(playback, bytes, (size_t)(separator - bytes), line, 1, expression, length / 2);
}


/* EN/RU: See playback_internal.h. / См. playback_internal.h. */
int fvm_styxrpc_source_breakpoint(FVM_StyxRpcPlayback *playback, const char *bytes,
    size_t size, unsigned long line, int enabled)
{
    return source_breakpoint(playback, bytes, size, line, enabled, NULL, 0);
}

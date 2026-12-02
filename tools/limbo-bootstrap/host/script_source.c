/* Copyright (c) 2026 bhgv
 * EN: Synthesize one ordinary Limbo module from an accepted script.
 * RU: Сборка обычного модуля Limbo из принятого скрипта.
 */
#include "script_source.h"
#include "workspace_io.h"
#include <stdlib.h>
#include <string.h>

#define AUTHORED "/__limbo_script_source" /* Original physical coordinates before path substitution. */

static const char *script_path; /* Root source argv, borrowed through serial symbol emission. */


/* EN/RU: See script_source.h. / См. script_source.h. */
int limbo_script_root(const char *path)
{
    size_t size = strlen(path);
    script_path = size >= 3 && !strcmp(path + size - 3, ".bs") ? path : NULL;
    return script_path != NULL;
}


/* EN/RU: See script_source.h. / См. script_source.h. */
const char *limbo_script_path(const char *name)
{
    return script_path && !strcmp(name, AUTHORED) ? script_path : name;
}


/* EN: Append size borrowed bytes into the current bounded module copy. Keep a
 * trailing NUL for the next append and leave the cursor unchanged on overflow.
 * RU: Добавить size байт в копию модуля. Сохранить завершающий NUL, при
 * превышении лимита оставить позицию прежней. */
static int append(char *module, size_t *used, const char *bytes, size_t size)
{
    if (size > LIMBO_WORKSPACE_FILE - *used)
    {
        return 0;
    }
    memcpy(module + *used, bytes, size);
    *used += size;
    module[*used] = '\0';
    return 1;
}


/* EN: Copy runs of consecutive declarations or statements from this tree.
 * Preserve original LF line and scalar column with the ordinary line directive
 * and indentation. The tree/source are borrowed; module and cursor are private.
 * RU: Скопировать соседние определения или инструкции. Сохранить исходную
 * строку LF и символьный столбец через #line и отступ. Дерево и текст
 * заимствуются, module и позиция принадлежат вызывающему. */
static int emit(const LimboTree *tree, int definitions, char *module, size_t *used)
{
    const char *source = limbo_tree_source(tree);
    LimboNode root;
    limbo_tree_node(tree, 0, &root);
    size_t scanned = 0, line = 1, start = 0, end = 0;
    int continuous = 0;
    for (size_t index = root.first_child; index != SIZE_MAX;)
    {
        LimboNode item, child;
        limbo_tree_node(tree, index, &item);
        limbo_tree_node(tree, item.first_child, &child);
        index = item.next_sibling;
        if ((!strcmp(child.kind, "Top")) != definitions)
        {
            continuous = 0;
            continue;
        }
        if (continuous)
        {
            if (!append(module, used, source + end, item.end - end))
            {
                return 0;
            }
        }
        else
        {
            for (; scanned < item.begin; ++scanned)
            {
                if (source[scanned] == '\n')
                {
                    ++line;
                    start = scanned + 1;
                }
            }
            char directive[96];
            int count = snprintf(directive, sizeof(directive), "\n#line %zu \"" AUTHORED "\"\n", line);
            size_t indent = 0;
            for (size_t point = start; point < item.begin; ++point)
            {
                indent += ((unsigned char)source[point] & 0xC0U) != 0x80U;
            }
            if (count < 0 || (size_t)count >= sizeof(directive) || !append(module, used, directive, (size_t)count) ||
                indent > LIMBO_WORKSPACE_FILE - *used)
            {
                return 0;
            }
            memset(module + *used, ' ', indent);
            *used += indent;
            if (!append(module, used, source + item.begin, item.end - item.begin))
            {
                return 0;
            }
        }
        end = item.end;
        continuous = 1;
    }
    return 1;
}


/* EN/RU: See script_source.h. / См. script_source.h. */
int limbo_script_wrap(const void *source, size_t size, char **out, size_t *length, LimboDiagnostic *error)
{
    static const char header[] = /* Private module ABI mirrored by scriptcmd.m. */
        "#line 1 \"" LIMBO_SCRIPT_GENERATED "\"\n"
        "implement __LimboScript;\n"
        "__LimboScript: module { __limbo_script_entry: fn(argv: list of string); };\n"
        "ARGS: array of string;\n";
    static const char entry[] = /* Populate global ARGS before any authored executable statement. */
        "\n#line 10 \"" LIMBO_SCRIPT_GENERATED "\"\n"
        "__limbo_script_entry(__limbo_script_argv: list of string) {\n"
        "    ARGS = array[len __limbo_script_argv] of string;\n"
        "    for (__limbo_script_i := 0; __limbo_script_argv != nil; __limbo_script_i++) {\n"
        "        ARGS[__limbo_script_i] = hd __limbo_script_argv;\n"
        "        __limbo_script_argv = tl __limbo_script_argv;\n"
        "    }\n";
    static const char footer[] = /* Complete the implicit entry outside authored coordinates. */
        "\n#line 20 \"" LIMBO_SCRIPT_GENERATED "\"\n}\n";
    LimboTree *tree = NULL;
    if (!limbo_script_tree(source, size, &tree, error))
    {
        return 0;
    }
    char *module = malloc(LIMBO_WORKSPACE_FILE + 1U);
    size_t used = 0;
    int ok = module &&
        append(module, &used, header, sizeof(header) - 1) && emit(tree, 1, module, &used) &&
        append(module, &used, entry, sizeof(entry) - 1) && emit(tree, 0, module, &used) &&
        append(module, &used, footer, sizeof(footer) - 1);
    limbo_tree_destroy(tree);
    if (!ok)
    {
        free(module);
        error->offset = -1;
        snprintf(error->message, sizeof(error->message), "cannot stage the implicit Limbo script module");
        return 0;
    }
    *out = module;
    *length = used;
    return 1;
}

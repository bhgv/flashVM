/* Copyright (c) 2026 bhgv
 * EN: Synthesize one ordinary Limbo module from an accepted script.
 * RU: Сборка обычного модуля Limbo из принятого скрипта.
 */
#include "script_source.h"
#include "workspace_io.h"
#include <stdlib.h>
#include <string.h>

static const char *script_path; /* Root source argv, borrowed through serial symbol emission. */


/* EN/RU: See script_source.h. / См. script_source.h. */
LimboScriptEntry limbo_script_root(const char *path, int workspace)
{
    size_t size = strlen(path);
    script_path = NULL;
    if (size >= 3 && !strcmp(path + size - 3, ".bs"))
    {
        return LimboScriptCommand;
    }
    return workspace && size >= 2 && !strcmp(path + size - 2, ".b") ?
        LimboScriptProgram : LimboScriptNone;
}


/* EN/RU: See script_source.h. / См. script_source.h. */
const char *limbo_script_path(const char *name)
{
    return script_path && (!strcmp(name, LIMBO_SCRIPT_AUTHORED) || limbo_script_initializer(name))
        ? script_path : name;
}


/* EN/RU: See script_source.h. / См. script_source.h. */
int limbo_script_initializer(const char *name)
{
    return script_path && !strcmp(name, LIMBO_SCRIPT_INITIALIZER);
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


/* EN: Copy the first direct child of parent with kind from the borrowed tree.
 * Return zero when absent and leave out unchanged.
 * RU: Скопировать первого прямого потомка parent вида kind из заимствованного
 * дерева. При отсутствии вернуть ноль и сохранить out. */
static int child(const LimboTree *tree, const LimboNode *parent, const char *kind, LimboNode *out)
{
    LimboNode node;
    for (size_t index = parent->first_child; limbo_tree_node(tree, index, &node); index = node.next_sibling)
    {
        if (!strcmp(node.kind, kind))
        {
            *out = node;
            return 1;
        }
    }
    return 0;
}


/* EN: Find the original offset of "=" for the borrowed Top declaration.
 * Return SIZE_MAX when there is no typed variable initializer.
 * RU: Найти "=" инициализатора типизированной переменной в узле Top.
 * Вернуть исходное смещение либо SIZE_MAX при отсутствии инициализатора. */
static size_t initializer_equals(const LimboTree *tree, const LimboNode *top)
{
    LimboNode named, tail, type, equals;
    if (child(tree, top, "NamedTop", &named) &&
        child(tree, &named, "DeclarationTail", &tail) &&
        child(tree, &tail, "DeclType", &type) &&
        child(tree, &type, "InitializerEquals", &equals))
    {
        return equals.begin;
    }
    return SIZE_MAX;
}


/* EN: Stage module definitions or executable entry code from the borrowed
 * tree. Keep just the type and names in the module definition. Mark the
 * entry's original statement for assignment to those same declarations.
 * Module and cursor are private. Preserve original line and scalar column.
 * RU: Записать модульные определения либо инструкции точки входа из дерева.
 * В определении модуля оставить имена и тип. Пометить исходную инструкцию
 * точки входа для присваивания этим же переменным. Буфер и позиция частные.
 * Сохранить исходную строку и символьный столбец. */
static int emit(const LimboTree *tree, int definitions, char *module, size_t *used)
{
    const char *source = limbo_tree_source(tree);
    LimboNode root;
    limbo_tree_node(tree, 0, &root);
    size_t scanned = 0, line = 1, start = 0, end = 0;
    int continuous = 0;
    for (size_t index = root.first_child; index != SIZE_MAX;)
    {
        LimboNode item, clause;
        limbo_tree_node(tree, index, &item);
        limbo_tree_node(tree, item.first_child, &clause);
        index = item.next_sibling;
        int top = !strcmp(clause.kind, "Top");
        size_t equals = top ? initializer_equals(tree, &clause) : SIZE_MAX;
        int split = equals != SIZE_MAX;
        if (!split && top != definitions)
        {
            continuous = 0;
            continue;
        }
        if (continuous && (definitions || !split))
        {
            if (!append(module, used, source + end, item.begin - end))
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
            const char *origin = split && !definitions ? LIMBO_SCRIPT_INITIALIZER : LIMBO_SCRIPT_AUTHORED;
            int count = snprintf(directive, sizeof(directive), "\n#line %zu \"%s\"\n", line, origin);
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
        }
        if (split && definitions)
        {
            if (!append(module, used, source + item.begin, equals - item.begin) ||
                !append(module, used, ";", 1))
            {
                return 0;
            }
        }
        else if (!append(module, used, source + item.begin, item.end - item.begin))
        {
            return 0;
        }
        end = item.end;
        continuous = !split;
    }
    return 1;
}


/* EN/RU: See script_source.h. / См. script_source.h. */
int limbo_script_wrap(const char *path, LimboScriptEntry mode, const void *source, size_t size,
                      char **out, size_t *length, LimboDiagnostic *error)
{
    static const char header[] = /* Shared module name and synthetic position. */
        "#line 1 \"" LIMBO_SCRIPT_GENERATED "\"\n"
        "implement __LimboScript;\n";
    static const char command_exports[] = /* Private module ABI mirrored by scriptcmd.m. */
        "__LimboScript: module { __limbo_script_entry: fn(argv: list of string); };\n";
    static const char program_exports[] = /* Ordinary Dis program ABI used by Run and Debug. */
        "__LimboScript: module { init: fn(); };\n";
    static const char globals[] = "ARGS: array of string;\n"; /* Available to any script function. */
    static const char command_entry[] = /* Populate ARGS before authored code. */
        "\n#line 10 \"" LIMBO_SCRIPT_GENERATED "\"\n"
        "__limbo_script_entry(__limbo_script_argv: list of string) {\n"
        "    ARGS = array[len __limbo_script_argv] of string;\n"
        "    for (__limbo_script_i := 0; __limbo_script_argv != nil; __limbo_script_i++) {\n"
        "        ARGS[__limbo_script_i] = hd __limbo_script_argv;\n"
        "        __limbo_script_argv = tl __limbo_script_argv;\n"
        "    }\n";
    static const char program_entry[] = /* Editor Run supplies no positional arguments. */
        "\n#line 10 \"" LIMBO_SCRIPT_GENERATED "\"\n"
        "init() {\n"
        "    ARGS = array[0] of string;\n";
    static const char footer[] = /* Complete the implicit entry outside authored coordinates. */
        "\n#line 20 \"" LIMBO_SCRIPT_GENERATED "\"\n}\n";
    LimboTree *tree = NULL;
    if (!limbo_script_tree(source, size, &tree, error))
    {
        return 0;
    }
    char *module = malloc(LIMBO_WORKSPACE_FILE + 1U);
    size_t used = 0;
    const char *exports = mode == LimboScriptProgram ? program_exports : command_exports;
    const char *entry = mode == LimboScriptProgram ? program_entry : command_entry;
    int ok = module &&
        append(module, &used, header, sizeof(header) - 1) && append(module, &used, exports, strlen(exports)) &&
        append(module, &used, globals, sizeof(globals) - 1) && emit(tree, 1, module, &used) &&
        append(module, &used, entry, strlen(entry)) && emit(tree, 0, module, &used) &&
        append(module, &used, footer, sizeof(footer) - 1);
    limbo_tree_destroy(tree);
    if (!ok)
    {
        free(module);
        error->offset = -1;
        snprintf(error->message, sizeof(error->message), "cannot stage the implicit Limbo script module");
        return 0;
    }
    script_path = path;
    *out = module;
    *length = used;
    return 1;
}

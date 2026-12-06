/* Copyright (c) 2026 bhgv
 * EN: Lower a Coco/R production graph and its inline actions to ActionScript.
 * RU: Понизить граф продукций Coco/R и вложенные действия до ActionScript.
 */
#include "emit.h"
#include "crs.h"
#include "runtime.h"
#include <stdarg.h>
#include <string.h>


/* EN/RU: See emit.h. / См. emit.h. */
void as_line(AsEmitter *emitter, const char *format, ...)
{
    for (int level = 0; level < emitter->depth; ++level)
    {
        fputs("    ", emitter->out);
    }
    va_list arguments;
    va_start(arguments, format);
    vfprintf(emitter->out, format, arguments);
    va_end(arguments);
}


/* EN/RU: See emit.h. / См. emit.h. */
void as_string(FILE *out, const char *bytes)
{
    fputc('"', out);
    for (const unsigned char *p = (const unsigned char *)bytes; *p; ++p)
    {
        if (*p == '\\' || *p == '"')
        {
            fputc('\\', out);
        }
        if (*p < 32 || *p > 126)
        {
            fprintf(out, "\\u%04x", *p);
        }
        else
        {
            fputc(*p, out);
        }
    }
    fputc('"', out);
}


/* EN: Preserve the explicit target code in a borrowed grammar span.
 * RU: Сохранить явно заданный целевой код в заимствованном фрагменте грамматики. */
static void action(FILE *out, long position, int length)
{
    for (int i = 0; i < length; ++i)
    {
        fputc(S_CurrentCh(position + i), out);
    }
}


/* EN: Emit an exact membership string without allocating a runtime array.
 * RU: Вывести строку точного членства без выделения массива в runtime. */
static void symbols(FILE *out, Set *set)
{
    fputs("\"|", out);
    const int last = Set_MaxIndex(set);
    for (int i = 0; i <= last; ++i)
    {
        if (Set_IsItem(set, i))
        {
            fprintf(out, "%d|", i);
        }
    }
    fputc('"', out);
}


/* EN: Use a user resolver or the computed FIRST/expected set of a graph position.
 * RU: Использовать условие автора или вычисленное множество FIRST/ожидаемых токенов. */
static void condition(AsEmitter *emitter, int graph, int expected)
{
    PGraphNode start = GetGraphP(graph);
    FILE *out = emitter->out;
    if (start && start->type == T_RESOLVER)
    {
        fputc('(', out);
        action(out, start->SEMPOS, start->SEMLEN);
        fputc(')', out);
        return;
    }
    Set set;
    Set_Init(&set);
    if (expected)
    {
        CompExpected(graph, emitter->rule, &set);
    }
    else
    {
        CompFirstSet(graph, &set);
    }
    fprintf(out, "%sIn(state.current[0], ", emitter->name);
    symbols(out, &set);
    fputc(')', out);
    Set_Done(&set);
}


/* EN: Emit a subgraph within the current procedure. The graph remains owned by Coco/R.
 * RU: Вывести подграф текущей процедуры. Граф принадлежит Coco/R. */
static void graph(AsEmitter *emitter, int position);


/* EN: Emit a repetition with a progress check and optional weak separator.
 * RU: Вывести повтор с проверкой продвижения и необязательным слабым разделителем. */
static void repetition(AsEmitter *emitter, PGraphNode node, int position)
{
    int inner = node->INNER;
    PGraphNode first = GetGraphP(inner);
    FILE *out = emitter->out;
    as_line(emitter, "var progress%d = true;\n", position);
    as_line(emitter, "var before%d = state.current[2];\n", position);
    as_line(emitter, "while (progress%d * state.current[0] * (", position);
    if (first->type == T_WT)
    {
        fprintf(out, "%sSeparator(state, %ld, ", emitter->name, first->SYMLINK);
        PSymSetNode separator = GetSymSetP(first->SETLINK1);
        PSymSetNode follow = GetSymSetP(first->SETLINK2);
        symbols(out, &separator->set);
        fputs(", ", out);
        symbols(out, &follow->set);
        fputc(')', out);
        inner = first->next;
    }
    else
    {
        condition(emitter, inner, 0);
    }
    fputs(")) {\n", out);
    ++emitter->depth;
    graph(emitter, inner);
    as_line(emitter, "progress%d = state.current[2] - before%d;\n", position, position);
    as_line(emitter, "before%d = state.current[2];\n", position);
    --emitter->depth;
    as_line(emitter, "}\n");
}


/* EN: Emit LL(1) alternatives in authored order, with a fallback syntax diagnostic.
 * RU: Вывести альтернативы LL(1) по порядку и диагностику при отсутствии совпадения. */
static void alternatives(AsEmitter *emitter, int start)
{
    for (int at = start; at;)
    {
        PGraphNode branch = GetGraphP(at);
        as_line(emitter, at == start ? "if (" : "else if (");
        condition(emitter, branch->INNER, 1);
        fputs(") {\n", emitter->out);
        ++emitter->depth;
        graph(emitter, branch->INNER);
        --emitter->depth;
        as_line(emitter, "}\n");
        at = branch->ALT;
    }
    as_line(emitter, "else {\n");
    ++emitter->depth;
    as_line(emitter, "%sError(state, state.noSymbol);\n", emitter->name);
    --emitter->depth;
    as_line(emitter, "}\n");
}


/* EN: Lower one borrowed sequence, preserving semantic action and call order.
 * RU: Понизить заимствованную последовательность с сохранением порядка действий и вызовов. */
static void graph(AsEmitter *emitter, int position)
{
    FILE *out = emitter->out;
    const char *name = emitter->name;
    for (int at = position; at > 0;)
    {
        PGraphNode node = GetGraphP(at);
        switch (node->type)
        {
        case T_T:
            as_line(emitter, "%sExpect(state, %ld);\n", name, node->SYMLINK);
            break;
        case T_WT:
        {
            PSymSetNode follow = GetSymSetP(node->SETLINK1);
            as_line(emitter, "%sExpectWeak(state, %ld, ", name, node->SYMLINK);
            symbols(out, &follow->set);
            fputs(");\n", out);
            break;
        }
        case T_NT:
            as_line(emitter, "%sRule%s(state", name, (GetNTermP(node->SYMLINK))->name);
            if (node->ALT)
            {
                PGraphNode attribute = GetGraphP(node->ALT);
                fputs(", ", out);
                action(out, attribute->SEMPOS, attribute->SEMLEN);
            }
            fputs(");\n", out);
            break;
        case T_OPT:
            as_line(emitter, "if (");
            condition(emitter, node->INNER, 0);
            fputs(") {\n", out);
            ++emitter->depth;
            graph(emitter, node->INNER);
            --emitter->depth;
            as_line(emitter, "}\n");
            break;
        case T_REP:
            repetition(emitter, node, at);
            break;
        case T_ALT:
            alternatives(emitter, at);
            break;
        case T_SEM:
            as_line(emitter, "%s", "");
            action(out, node->SEMPOS, node->SEMLEN);
            fputc('\n', out);
            break;
        case T_ANY:
        case T_SYNC:
        {
            PSymSetNode set = GetSymSetP(node->SETLINK1);
            as_line(emitter, "%s%s(state, ", name, node->type == T_ANY ? "Any" : "Sync");
            symbols(out, &set->set);
            fputs(");\n", out);
            break;
        }
        default:
            break;
        }
        at = node->next;
    }
}


/* EN: Emit the runtime template with names private to the grammar's prefix.
 * RU: Вывести шаблон runtime с именами, принадлежащими префиксу грамматики. */
static void runtime(AsEmitter *emitter)
{
    FILE *out = emitter->out;
    const char *position = as_runtime;
    while (*position)
    {
        if (!strncmp(position, "@P@", 3))
        {
            fputs(emitter->name, out);
            position += 3;
        }
        else if (!strncmp(position, "@F@", 3))
        {
            fputs(emitter->dialect == 3 ? "        private static function" : "function", out);
            position += 3;
        }
        else
        {
            fputc(*position++, out);
        }
    }
}


/* EN: Write per-grammar pragma actions, receiving only the copied parse state.
 * RU: Записать действия прагм грамматики, принимающие только состояние парсера. */
static void pragmas(AsEmitter *emitter, const char *method)
{
    as_line(emitter, "%s %sPragma(state) {\n", method, emitter->name);
    ++emitter->depth;
    for (int i = 0; i < Collection_Count(&pragma_tab); ++i)
    {
        PPragmaNode pragma = GetPragmaP(i);
        if (pragma->has_attr)
        {
            as_line(emitter, "if (!(state.current[0] - %d)) {\n", no_sym + 1 + i);
            action(emitter->out, pragma->sem_text.pos, pragma->sem_text.len);
            fputc('\n', emitter->out);
            as_line(emitter, "}\n");
        }
    }
    --emitter->depth;
    as_line(emitter, "}\n\n");
}


/* EN/RU: See emit.h. / См. emit.h. */
int as_emit(FILE *out, const char *name, int dialect)
{
    AsEmitter emitter = {out, name, dialect, 0, 0};
    const char *method = dialect == 3 ? "private static function" : "function";
    fputs("// Copyright (c) 2026 bhgv\n", out);
    fprintf(out, "// Generated by Coco/R ActionScript %d.\n\n", dialect);
    if (dialect == 3)
    {
        fprintf(out, "package {\n    public class %sParser {\n", name);
        emitter.depth = 2;
    }
    if (global_defs.len)
    {
        action(out, global_defs.pos, global_defs.len);
        fputc('\n', out);
    }
    runtime(&emitter);
    pragmas(&emitter, method);
    for (int i = 1; i < Collection_Count(&nterm_tab); ++i)
    {
        PNTermNode rule = GetNTermP(i);
        emitter.rule = i;
        as_line(&emitter, "%s %sRule%s(state", method, name, rule->name);
        if (rule->has_attr)
        {
            PGraphNode attribute = GetGraphP(rule->attr);
            fputs(", ", out);
            action(out, attribute->SEMPOS, attribute->SEMLEN);
        }
        fputs(") {\n", out);
        ++emitter.depth;
        graph(&emitter, rule->graph);
        --emitter.depth;
        as_line(&emitter, "}\n\n");
    }
    if (dialect == 3)
    {
        as_line(&emitter, "public static function parse(source:String, actions:Object):Array {\n");
    }
    else
    {
        as_line(&emitter, "function %sParse(source, actions) {\n", name);
    }
    ++emitter.depth;
    as_line(&emitter, "var state = [];\n");
    as_line(&emitter, "state.source = source;\n");
    as_line(&emitter, "state.actions = actions;\n");
    as_line(&emitter, "state.position = 0;\n");
    as_line(&emitter, "state.line = 1;\n");
    as_line(&emitter, "state.column = 1;\n");
    as_line(&emitter, "state.previous = [0, \"\", 0, 1, 1];\n");
    as_line(&emitter, "state.errors = [];\n");
    PSymSetNode sync = GetSymSetP(ALL_SYNCS);
    as_line(&emitter, "state.sync = ");
    symbols(out, &sync->set);
    fputs(";\n", out);
    as_tables(&emitter);
    as_line(&emitter, "%sNext(state);\n", name);
    as_line(&emitter, "%sRule%s(state);\n", name, name);
    as_line(&emitter, "%sExpect(state, 0);\n", name);
    as_line(&emitter, "return state.errors;\n");
    --emitter.depth;
    as_line(&emitter, "}\n");
    if (dialect == 3)
    {
        fputs("    }\n}\n", out);
    }
    return ferror(out) != 0;
}

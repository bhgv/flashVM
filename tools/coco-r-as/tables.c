/* Copyright (c) 2026 bhgv
 * EN: Serialize the Coco/R DFA, comments and literal table to numeric AS arrays.
 * RU: Записать DFA, комментарии и таблицу литералов Coco/R в массивы AS.
 */
#include "emit.h"
#include "cra.h"
#include <string.h>


/* EN: Test whether a borrowed transition accepts one byte value.
 * RU: Проверить переход для одного значения байта. */
static int accepts(PTransNode transition, int byte)
{
    if (transition->type == T_CHAR)
    {
        return transition->sym == byte;
    }
    PClassNode characters = GetClassP(transition->sym);
    return Set_IsItem(&characters->data, byte);
}


/* EN: Copy ranges of equivalent character edges and each state's accepting symbol.
 * RU: Скопировать диапазоны равносильных переходов и терминал каждого состояния. */
static void states(AsEmitter *emitter)
{
    Collection *table = CocoStates();
    as_line(emitter, "state.edges = [];\n");
    as_line(emitter, "state.finals = [];\n");
    for (int i = 0; i < Collection_Count(table); ++i)
    {
        PStateNode state = Collection_At(table, i);
        if (state->gen_state_no < 0)
        {
            continue;
        }
        as_line(emitter, "var edges%d = [];\n", i);
        as_line(emitter, "state.edges[%d] = edges%d;\n", i, i);
        int token = state->end_of;
        if (token >= FIRST_PRAGMA)
        {
            token = no_sym + 1 + token - FIRST_PRAGMA;
        }
        as_line(emitter, "state.finals[%d] = %d;\n", i, token);
        for (int j = 0; j < Collection_Count(&state->trans_list); ++j)
        {
            PTransNode transition = Collection_At(&state->trans_list, j);
            if (transition->type == T_NONE)
            {
                continue;
            }
            int next = Set_MinIndex(&transition->to_states);
            for (int byte = 0; byte < 256; ++byte)
            {
                if (!accepts(transition, byte))
                {
                    continue;
                }
                int first = byte;
                while (byte < 255 && accepts(transition, byte + 1))
                {
                    ++byte;
                }
                as_line(emitter, "edges%d.push([%d, %d, %d, %d]);\n", i, first, byte,
                        next, transition->tc == T_CONTEXT);
            }
        }
    }
}


/* EN: Emit literal remapping for tokens recognized by a character class.
 * RU: Записать переотображение литералов, распознанных классом символов. */
static void literals(AsEmitter *emitter)
{
    as_line(emitter, "state.literals = [];\n");
    for (int i = 0; i < Collection_Count(&term_tab); ++i)
    {
        PTermNode token = GetTermP(i);
        if (token->type == T_LITTOKEN)
        {
            char literal[MAX_ID_LEN + 1];
            literal[0] = '@';
            strcpy(literal + 1, token->name + 1);
            literal[strlen(literal) - 1] = '\0';
            as_line(emitter, "state.literals[");
            as_string(emitter->out, literal);
            fprintf(emitter->out, "] = %d;\n", i);
        }
    }
}


/* EN: Emit standard scanner tables and grammar-specific comment rules.
 * RU: Записать таблицы сканера и правила комментариев этой грамматики. */
void as_tables(AsEmitter *emitter)
{
    as_line(emitter, "state.ignoreCase = %d;\n", ignore_case);
    as_line(emitter, "state.noSymbol = %d;\n", no_sym);
    as_line(emitter, "state.ignored = [];\n");
    int ignored = FindClass("@ignore_chars");
    if (ignored >= 0)
    {
        PClassNode characters = GetClassP(ignored);
        for (int byte = 0; byte < 256; ++byte)
        {
            if (Set_IsItem(&characters->data, byte))
            {
                as_line(emitter, "state.ignored[%d] = true;\n", byte);
            }
        }
    }
    states(emitter);
    literals(emitter);
    as_line(emitter, "state.comments = [];\n");
    Collection *comments = CocoComments();
    for (int i = 0; i < Collection_Count(comments); ++i)
    {
        PCommentNode comment = Collection_At(comments, i);
        as_line(emitter, "state.comments.push([");
        as_string(emitter->out, comment->start_token);
        fputs(", ", emitter->out);
        as_string(emitter->out, comment->end_token);
        fprintf(emitter->out, ", %d]);\n", comment->nested);
    }
}

/* Copyright (c) 2026 bhgv
 * EN: Verify the FIR instruction graph, SSA uses and control flow.
 * RU: Проверять граф инструкций, использования SSA и ветвления FIR.
 */

/* EN: Count a verified SSA list within limit. / RU: Подсчитать проверенный список SSA в пределах limit. */
static int operand_count(const FirModule *module, int value, unsigned limit)
{
    unsigned count = 0;
    while (value >= 0 && count < limit)
    {
        int definition = module->values[value].definition;
        if (definition < 0 || module->instructions[definition].removed ||
            module->instructions[definition].op != O_AS_ARG)
        {
            return -1;
        }
        value = module->instructions[definition].b;
        ++count;
    }
    return value < 0 ? (int)count : -1;
}


/* EN: Count call arguments within the call ABI limit.
 * RU: Подсчитать аргументы вызова в пределах ABI. */
static int argument_count(const FirModule *module, int value)
{
    return operand_count(module, value, module->source_semantics == FIR_ABC_PROJECT ?
        FIR_ABC_CALL_ARGUMENTS : FIR_AS_ARGUMENTS);
}


/* EN: Check a counted, already validated argument chain against copied flags.
 * RU: Сверить проверенную цепочку аргументов с переданными флагами сигнатуры. */
static int abc_argument_types(const FirModule *module, int head, unsigned flags)
{
    unsigned position = 0;
    for (int value = head; value >= 0; ++position)
    {
        const FirInstruction *item = &module->instructions[module->values[value].definition];
        const FirValue *value_type = &module->values[item->a];
        const FirOp producer = module->instructions[value_type->definition].op;
        if (!fir_abc_accepts(flags, position, value_type->type) ||
            (fir_abc_callback_arity(flags, position) >= 0 && producer != O_ABC_FUNCTION &&
                producer != O_ABC_BOUND && producer != O_ABC_STATIC_GET))
        {
            return 0;
        }
        value = item->b;
    }
    return 1;
}


#include "ir_verify_exceptions.inc"


/* EN: Check reachable CFG blocks, dominance, SSA and retained-owner flow.
 * Borrow m while checking. On failure return zero with a bounded diagnostic.
 * RU: Проверить достижимые блоки, доминирование, SSA и владение. При ошибке
 * вернуть ноль и ограниченную диагностику. Код модуля не выполняется. */
int fir_verify(FirModule *m, char *error, size_t cap)
{
    unsigned char edge[FIR_BLOCKS][FIR_BLOCKS] = {{0}};
    unsigned char dom[FIR_BLOCKS][FIR_BLOCKS], reachable[FIR_BLOCKS] = {0};
    int first[FIR_BLOCKS], last[FIR_BLOCKS], terminated[FIR_BLOCKS] = {0};
    int i, b, j, k, changed, entry;
    int previous = -1; /* Live instructions must form contiguous blocks beginning with the entry. */
    /* Public C callers can build IR themselves; reject indices before any
     * table lookup. Removed instructions retain definitions but no live CFG. */
    if (!m || m->count < 1 || m->count > FIR_LIMIT || m->value_count < 0 || m->value_count > FIR_LIMIT ||
        m->block_count < 1 || m->block_count > FIR_BLOCKS)
    {
        return fail(error, cap, "invalid IR table counts");
    }
    const int abc = m->source_language == FIR_AS3 && m->source_semantics == FIR_ABC_PROJECT;
    if ((unsigned)m->source_language > FIR_LIMBO || (unsigned)m->source_semantics > FIR_ABC_PROJECT ||
        (!m->source_language != !m->source_semantics) ||
        (m->source_language && (m->source_language == FIR_LIMBO
                                    ? (m->source_semantics != FIR_LIMBO_I32 && m->source_semantics != FIR_LIMBO_REAL &&
                                       m->source_semantics != FIR_LIMBO_TABLES)
                                    : m->source_semantics != FIR_AVM1_NUMERIC && !abc)))
    {
        return fail(error, cap, "incompatible source language/semantics profile");
    }
    int avm1_view = m->source_language == FIR_AS1 || m->source_language == FIR_AS2;
    if (m->avm1_frame && (m->avm1_frame != 1 || !avm1_view))
    {
        return fail(error, cap, "avm1_frame requires the AS1 or AS2 source profile");
    }
    if (m->avm1_method[0] && (!m->avm1_frame || !symbol_name(m->avm1_method, '@')))
    {
        return fail(error, cap, "invalid AVM1 root method name");
    }
    if (m->avm1_asinc && (m->avm1_asinc != 1 || !m->avm1_method[0]))
    {
        return fail(error, cap, "avm1_asinc requires a named root method");
    }
    if (m->avm1_capture_count > FIR_AVM1_CAPTURES || (m->avm1_capture_count && !m->avm1_method[0]) ||
        m->avm1_worker_count > FIR_AVM1_WORKERS || m->avm1_worker_bytes > FIR_AVM1_WORKER_TEXT ||
        (m->avm1_worker_count && !avm1_view))
    {
        return fail(error, cap, "invalid AVM1 worker metadata");
    }
    for (unsigned p = 0; p < m->avm1_capture_count; ++p)
    {
        const char *name = m->avm1_captures[p];
        if (!symbol_name(name, '@') || strchr(name, '.'))
        {
            return fail(error, cap, "invalid AVM1 capture name");
        }
        for (unsigned q = 0; q < p; ++q)
        {
            if (!strcmp(name, m->avm1_captures[q]))
            {
                return fail(error, cap, "duplicate AVM1 capture");
            }
        }
    }
    size_t worker_end = 0;
    for (unsigned p = 0; p < m->avm1_worker_count; ++p)
    {
        const FirAvm1Worker *worker = &m->avm1_workers[p];
        if (!symbol_name(worker->name, '@') || worker->start != worker_end || !worker->size ||
            worker->size > m->avm1_worker_bytes - worker_end)
        {
            return fail(error, cap, "invalid inline AVM1 worker definition");
        }
        for (unsigned q = 0; q < p; ++q)
        {
            if (!strcmp(worker->name, m->avm1_workers[q].name))
            {
                return fail(error, cap, "duplicate inline AVM1 worker definition");
            }
        }
        worker_end += worker->size;
    }
    if (worker_end != m->avm1_worker_bytes)
    {
        return fail(error, cap, "unreferenced AVM1 worker text");
    }
    if (m->avm1_parameter_count > sizeof(m->avm1_parameters) / sizeof(*m->avm1_parameters) ||
        (m->avm1_parameter_count && !m->avm1_method[0]))
    {
        return fail(error, cap, "invalid AVM1 method parameter count");
    }
    for (unsigned p = 0; p < m->avm1_parameter_count; ++p)
    {
        const char *name = m->avm1_parameters[p];
        if (!symbol_name(name, '@') || strchr(name, '.'))
        {
            return fail(error, cap, "invalid AVM1 method parameter name");
        }
        for (unsigned q = 0; q < p; ++q)
        {
            if (!strcmp(name, m->avm1_parameters[q]))
            {
                return fail(error, cap, "duplicate AVM1 method parameter");
            }
        }
    }
    if (!symbol_name(m->module, '@'))
    {
        return fail(error, cap, "invalid module spelling");
    }
    for (b = 0; b < m->block_count; ++b)
    {
        if (!symbol_name(m->blocks[b].name, '^'))
        {
            return fail(error, cap, "unterminated block name");
        }
        for (j = 0; j < b; ++j)
        {
            if (!strcmp(m->blocks[b].name, m->blocks[j].name))
            {
                return fail(error, cap, "duplicate block spelling %s", m->blocks[b].name);
            }
        }
    }
    for (i = 0; i < m->value_count; ++i)
    {
        int d = m->values[i].definition;
        if (!symbol_name(m->values[i].name, '%') || d < -1 || d >= m->count ||
            (unsigned)m->values[i].type > T_AS_SLOT ||
            (d >= 0 && (m->instructions[d].result != i || m->instructions[d].type != m->values[i].type)))
        {
            return fail(error, cap, "invalid value definition table");
        }
        for (j = 0; j < i; ++j)
        {
            if (!strcmp(m->values[i].name, m->values[j].name))
            {
                return fail(error, cap, "duplicate value spelling %s", m->values[i].name);
            }
        }
    }
    for (i = 0; i < m->count; ++i)
    {
        FirInstruction *in = &m->instructions[i];
        int unary, binary, optional_second;
        if ((unsigned)in->op > O_ABC_APPLY_TYPE || (unsigned)in->type > T_AS_SLOT || in->block < 0 ||
            in->block >= m->block_count || in->result < -1 || in->result >= m->value_count || in->a < -1 ||
            in->a >= m->value_count || in->b < -1 || in->b >= m->value_count || in->yes < -1 ||
            in->yes >= m->block_count || in->no < -1 || in->no >= m->block_count || !memchr(in->text, 0, FIR_TEXT))
        {
            return fail(error, cap, "invalid instruction fields");
        }
        if (in->removed)
        {
            continue;
        }
        if ((in->op == O_STRING || in->op >= O_AS_GLOBAL_GET) &&
            !fir_utf8((const unsigned char *)in->text, strlen(in->text)))
        {
            return fail(error, cap, "invalid UTF-8 string constant");
        }
        if ((in->op == O_AS_GLOBAL_GET || in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET) &&
            (!in->text[0] || !strncmp(in->text, "__fir1$", 7)))
        {
            return fail(error, cap, "empty or reserved AS global binding");
        }
        if (in->op == O_AS_WORKER)
        {
            unsigned which = 0;
            while (which < m->avm1_worker_count && strcmp(m->avm1_workers[which].name, in->text))
            {
                ++which;
            }
            if (which == m->avm1_worker_count || in->integer < 0 || in->integer > 2)
            {
                return fail(error, cap, "missing or invalid inline AVM1 worker");
            }
        }
        if (in->op == O_AS_LOCAL_SET && !m->avm1_frame)
        {
            return fail(error, cap, "AS local binding requires a method body");
        }
        if ((in->op == O_BOOL && in->integer != 0 && in->integer != 1) || (in->op == O_F64 && !isfinite(in->real)))
        {
            return fail(error, cap, "invalid constant payload");
        }
        unary = in->op == O_AS_TO_BOOLEAN || in->op == O_I32_LOAD || in->op == O_F64_LOAD ||
                in->op == O_BOOL_NOT || in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET ||
                in->op == O_REF_LOCAL || in->op == O_REF_LOAD || in->op == O_BIG_LOAD || in->op == O_TABLE_LOCK ||
                in->op == O_TABLE_UNLOCK || in->op == O_RUNE_TEXT || in->op == O_STRING_LEN || in->op == O_BOOL_LOAD ||
                in->op == O_TABLE_COUNT || in->op == O_TABLE_HAS || in->op == O_TABLE_DELETE || in->op == O_COPY ||
                in->op == O_NUMBER || in->op == O_RECV || in->op == O_TRACE || in->op == O_CLOSE || in->op == O_IF ||
                in->op == O_TABLE_LOAD || in->op == O_TABLE_LEN || in->op == O_TABLE_KEYS || in->op == O_KEYS_LEN ||
                in->op == O_VALUE_TYPE || in->op == O_TO_BIG || in->op == O_TO_INT || in->op == O_TO_TEXT ||
                in->op == O_ABC_SET || in->op == O_ABC_COERCE || in->op == O_ABC_AS_TYPE || in->op == O_ABC_IS_TYPE ||
                in->op == O_ABC_STATIC_GET || in->op == O_ABC_DEBUG_LOCAL || in->op == O_ABC_THROW ||
                in->op == O_BIG_NEG || in->op == O_BIG_NOT || in->op == O_AS_LOCAL || in->op == O_AS_LOAD ||
                in->op == O_ABC_LOCAL_REF || in->op == O_ABC_TYPED_LOCAL_REF || in->op == O_ABC_TASK_CLOSURE ||
                in->op == O_ABC_CAPTURE_REF;
        binary = (in->op >= O_ABC_HASNEXT2 && in->op <= O_ABC_NEXTVALUE) ||
                 in->op == O_ABC_APPLY_TYPE ||
                 in->op == O_AS_MEMBER_GET || in->op == O_AS_MEMBER_PUT || in->op == O_AS_MEMBER_ARGS || in->op == O_I32_STORE || in->op == O_F64_STORE ||
                 in->op == O_F64_EQ || in->op == O_F64_LT ||
                 in->op == O_F64_LE || in->op == O_BOOL_EQ || in->op == O_I32_AND || in->op == O_I32_OR ||
                 in->op == O_I32_XOR || in->op == O_AS_MEMBER_SET || in->op == O_REF_STORE || in->op == O_BIG_STORE ||
                 in->op == O_STRING_LT || in->op == O_I32_SHL || in->op == O_I32_SHR || in->op == O_STRING_EQ ||
                 in->op == O_STRING_CONCAT || in->op == O_I32_DIV || in->op == O_I32_MOD || in->op == O_STRING_AT ||
                 in->op == O_STRING_SLICE || in->op == O_BOOL_STORE || (in->op >= O_ADD && in->op <= O_ASADD) ||
                 in->op == O_SEND || in->op == O_TABLE_INDEX || (in->op >= O_BIG_ADD && in->op <= O_BIG_MUL) ||
                 (in->op >= O_BIG_DIV && in->op <= O_BIG_XOR) || in->op == O_BIG_SHL || in->op == O_BIG_SHR ||
                 in->op == O_BIG_LT || in->op == O_BIG_EQ || in->op == O_KEYS_AT || in->op == O_TABLE_STORE ||
                 in->op == O_BIG_RANGE || in->op == O_TABLE_SLICE || in->op == O_TABLE_RANGE ||
                 in->op == O_TABLE_SPLICE || in->op == O_STRING_RANGE || in->op == O_STRING_SPLICE ||
                 in->op == O_STRING_CHAR_RANGE || (in->op >= O_AS_MOD && in->op <= O_AS_USHR) ||
                 in->op == O_ABC_STATIC_SET || (in->op >= O_ABC_IN && in->op <= O_ABC_AS_TYPE_LATE) || in->op == O_AS_STORE ||
                 (in->op >= O_AS_LT && in->op <= O_AS_STRICT_EQ);
        optional_second = in->op == O_AS_MEMBER_CALL || in->op == O_AS_ARG ||
                          in->op == O_AS_CONSTRUCT || in->op == O_ABC_INVOKE || in->op == O_ABC_APPLY ||
                          in->op == O_ABC_STATIC_CALL || in->op == O_ABC_STATIC_VOID || in->op == O_ABC_ARRAY_LITERAL;
        if ((in->op != O_RETURN && in->op != O_ABC_CALL && in->op != O_ABC_CALL_VOID &&
                in->op != O_ABC_METHOD && in->op != O_ABC_INVOKE &&
                in->op != O_ABC_ARRAY_LITERAL && in->op != O_ABC_OBJECT_LITERAL &&
                (in->a >= 0) != (unary || binary || optional_second)) ||
            (!optional_second && (in->b >= 0) != binary) ||
            (in->op != O_ABC_CATCH && (in->yes >= 0) != (in->op == O_IF || in->op == O_JUMP || in->op == O_ABC_TRY)) ||
            (in->no >= 0) != (in->op == O_IF || in->op == O_ABC_TRY) ||
            (in->result >= 0 && m->values[in->result].definition != i))
        {
            return fail(error, cap, "invalid operand/target arity");
        }
    }
    for (b = 0; b < m->block_count; ++b)
    {
        first[b] = last[b] = -1;
        if (!m->blocks[b].defined)
        {
            return fail(error, cap, "undefined block %s", m->blocks[b].name);
        }
    }
    for (i = 0; i < m->count; ++i)
    {
        FirInstruction *in = &m->instructions[i];
        if (in->removed)
        {
            continue;
        }
        b = in->block;
        if (previous < 0 && b != m->instructions[0].block)
        {
            return fail(error, cap, "first live block must be the entry block");
        }
        if (previous != b && first[b] >= 0)
        {
            return fail(error, cap, "interleaved live block layout");
        }
        previous = b;
        if (terminated[b])
        {
            return fail(error, cap, "line %d: instruction after terminator", in->line);
        }
        if (first[b] < 0)
        {
            first[b] = i;
        }
        last[b] = i;
        if (((in->op < O_TRACE ||
              (in->op > O_RETURN && in->op != O_TABLE_STORE && in->op != O_BOOL_STORE && in->op != O_I32_STORE &&
               in->op != O_F64_STORE && in->op != O_BIG_STORE && in->op != O_REF_STORE && in->op != O_TABLE_SPLICE &&
               in->op != O_TABLE_LOCK && in->op != O_TABLE_UNLOCK && in->op != O_AS_GLOBAL_SET &&
               in->op != O_AS_MEMBER_SET && in->op != O_AS_MEMBER_PUT && in->op != O_AS_LOCAL_SET &&
               in->op != O_AS_STORE && in->op != O_ABC_SET && in->op != O_ABC_INVOKE && in->op != O_ABC_CALL_VOID &&
               in->op != O_ABC_STATIC_SET && in->op != O_ABC_STATIC_VOID &&
               in->op != O_ABC_DEBUG_LOCAL && in->op != O_ABC_THROW && in->op != O_ABC_TRY))) != (in->result >= 0))
        {
            return fail(error, cap, "line %d: wrong result arity", in->line);
        }
        if (in->op == O_IF || in->op == O_JUMP || in->op == O_RETURN ||
            in->op == O_ABC_THROW || in->op == O_ABC_TRY)
        {
            terminated[b] = 1;
            if (in->yes >= 0)
            {
                edge[b][in->yes] = 1;
            }
            if (in->no >= 0)
            {
                edge[b][in->no] = 1;
            }
        }
    }
    if (abc && !verify_exception_layout(m, first, edge, error, cap))
    {
        return 0;
    }
    entry = m->instructions[0].block;
    reachable[entry] = 1;
    do
    {
        changed = 0;
        for (b = 0; b < m->block_count; ++b)
        {
            if (reachable[b])
            {
                for (j = 0; j < m->block_count; ++j)
                {
                    if (edge[b][j] && !reachable[j])
                    {
                        reachable[j] = 1;
                        changed = 1;
                    }
                }
            }
        }
    } while (changed);
    for (b = 0; b < m->block_count; ++b)
    {
        if (first[b] < 0 || !terminated[b])
        {
            return fail(error, cap, "empty/unterminated block %s", m->blocks[b].name);
        }
        if (!reachable[b])
        {
            return fail(error, cap, "unreachable block %s", m->blocks[b].name);
        }
        for (j = 0; j < m->block_count; ++j)
        {
            dom[b][j] = (unsigned char)(b == entry ? j == entry : 1);
        }
    }
    do
    {
        changed = 0;
        for (b = 0; b < m->block_count; ++b)
        {
            if (b != entry)
            {
                for (j = 0; j < m->block_count; ++j)
                {
                    int value = 1;
                    for (k = 0; k < m->block_count; ++k)
                    {
                        if (edge[k][b])
                        {
                            value &= dom[k][j];
                        }
                    }
                    if (j == b)
                    {
                        value = 1;
                    }
                    if (dom[b][j] != value)
                    {
                        dom[b][j] = (unsigned char)value;
                        changed = 1;
                    }
                }
            }
        }
    } while (changed);
    for (i = 0; i < m->count; ++i)
    {
        FirInstruction *in = &m->instructions[i];
        FirType a = T_VOID, c = T_VOID, expected = T_VOID;
        int operands[2] = {in->a, in->b};
        if (in->removed)
        {
            continue;
        }
        for (j = 0; j < 2; ++j)
        {
            if (operands[j] >= 0)
            {
                int d = m->values[operands[j]].definition;
                if (d < 0 || m->instructions[d].removed || !dom[in->block][m->instructions[d].block] ||
                    (in->block == m->instructions[d].block && d >= i))
                {
                    return fail(error, cap, "line %d: undefined/non-dominating operand", in->line);
                }
            }
        }
        if (in->a >= 0)
        {
            a = m->values[in->a].type;
        }
        if (in->b >= 0)
        {
            c = m->values[in->b].type;
        }
        switch (in->op)
        {
#include "ir_verify_scalar.inc"
#include "ir_verify_managed.inc"
        default:
            break;
        }
        if (expected != in->type)
        {
            goto bad_type;
        }
        continue;
    bad_type:
        return fail(error, cap, "line %d: operand/result type mismatch", in->line);
    }
    if (!reference_init_flow(m, first, last, edge, error, cap))
    {
        return 0;
    }
    return lease_flow(m, first, last, edge, error, cap);
}

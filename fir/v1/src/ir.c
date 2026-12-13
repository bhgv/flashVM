/* FIR 1.0 SSA verifier and canonical printer. Parsing lives in the
 * Coco/R grammar compiler/fir1.atg and its semantic builder. */
#include "builder.h"
#include "fir_abc_display.h"
#include "fir_abc_names.h"
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <inttypes.h>
#include <stdlib.h>


/* Shared bounded UTF-8 validator from fir1_io; no parser or VM state is acquired. */
extern int fir_utf8(const unsigned char *, size_t);


/* Format a bounded verifier diagnostic and return failure. */
static int fail(char *error, size_t cap, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(error, cap, format, args);
    va_end(args);
    return 0;
}


/* Public IR spelling has the same bounded ASCII grammar as .fir input. */
static int symbol_name(const char *text, char prefix)
{
    size_t i;
    if (!memchr(text, 0, FIR_TEXT) || text[0] != prefix || !text[1])
    {
        return 0;
    }
    for (i = 1; text[i]; ++i)
    {
        unsigned ch = (unsigned char)text[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_' ||
              (i > 1 && ((ch >= '0' && ch <= '9') || ch == '.'))))
        {
            return 0;
        }
    }
    return 1;
}

static const char *const types[] = {
    "void",      "i32",         "f64",        "bool",      "string",    "any",       "channel",     "i64",
    "table.big", "table.slot",  "big.range",  "keys",      "table.key", "bool.slot", "table.range", "string.range",
    "i64.slot",  "string.cell", "table.cell", "keys.cell", "key.cell",  "i32.slot",  "f64.slot", "as.args", "as.slot"};


/* EN: Return the canonical spelling of a checked FIR type.
 * RU: Вернуть каноническое имя проверенного типа FIR. */
const char *fir_type_spelling(FirType type)
{
    return types[type];
}


static const char *const ops[] = {"const.i32",
                                  "const.f64",
                                  "const.bool",
                                  "const.string",
                                  "copy",
                                  "i32.add.wrap",
                                  "i32.sub.wrap",
                                  "i32.mul.wrap",
                                  "i32.lt.signed",
                                  "i32.eq",
                                  "f64.add",
                                  "f64.sub",
                                  "f64.mul",
                                  "f64.div",
                                  "as.add",
                                  "as.to_number",
                                  "limbo.chan_create",
                                  "limbo.chan_recv",
                                  "trace",
                                  "limbo.chan_send",
                                  "limbo.chan_close",
                                  "if",
                                  "jump",
                                  "return",
                                  "const.i64",
                                  "table.new",
                                  "table.index",
                                  "table.load",
                                  "table.store",
                                  "table.len",
                                  "range.big",
                                  "table.slice",
                                  "table.keys",
                                  "keys.len",
                                  "keys.at",
                                  "value.type",
                                  "value.big",
                                  "value.text",
                                  "big.add",
                                  "big.sub",
                                  "big.mul",
                                  "big.neg",
                                  "big.div",
                                  "big.mod",
                                  "big.and",
                                  "big.or",
                                  "big.xor",
                                  "big.not",
                                  "big.lt.signed",
                                  "big.eq",
                                  "value.int",
                                  "big.shl",
                                  "big.shr",
                                  "table.count",
                                  "table.has",
                                  "table.delete",
                                  "bool.local",
                                  "bool.store",
                                  "bool.load",
                                  "string.len",
                                  "string.at",
                                  "string.slice",
                                  "i32.div.signed",
                                  "i32.mod.signed",
                                  "string.concat",
                                  "string.eq",
                                  "i32.shl.checked",
                                  "i32.shr.checked",
                                  "string.lt",
                                  "table.range",
                                  "table.splice",
                                  "string.range",
                                  "string.splice",
                                  "string.char.range",
                                  "rune.text",
                                  "table.lock",
                                  "table.unlock",
                                  "big.local",
                                  "big.load",
                                  "big.store",
                                  "ref.local",
                                  "ref.load",
                                  "ref.store",
                                  "ref.nil",
                                  "as.global_get",
                                  "as.global_set",
                                  "as.member_set",
                                  "i32.and",
                                  "i32.or",
                                  "i32.xor",
                                  "bool.not",
                                  "bool.eq",
                                  "f64.eq",
                                  "f64.lt",
                                  "f64.le",
                                  "i32.local",
                                  "i32.store",
                                  "i32.load",
                                  "f64.local",
                                  "f64.store",
                                  "f64.load",
                                  "as.member_call",
                                  "as.to_boolean",
                                  "as.arg",
                                  "as.member_call_args",
                                  "as.member_get",
                                  "as.member_put",
                                  "as.local_set",
                                  "as.worker",
                                  "as.mod",
                                  "as.bitand",
                                  "as.bitor",
                                  "as.bitxor",
                                  "as.shl",
                                  "as.shr",
                                  "as.ushr",
                                  "as.construct",
                                  "as.local",
                                  "as.store",
                                  "as.load",
                                  "as.lt",
                                  "as.gt",
                                  "as.le",
                                  "as.ge",
                                  "as.eq",
                                  "as.strict_eq",
                                  "abc.param",
                                  "abc.call",
                                  "abc.get",
                                  "abc.set",
                                  "abc.invoke",
                                  "abc.function",
                                  "abc.method",
                                  "abc.bound"};


/* Map a private retained-cell type to its exact source payload type.
 * cell is a copied enum; return T_VOID for unsupported/noncell types. No owner,
 * allocation or mutable state is accessed; verification remains serial. */
static FirType reference_payload(FirType cell)
{
    switch (cell)
    {
    case T_STRING_CELL:
        return T_STRING;
    case T_TABLE_CELL:
        return T_TABLE_BIG;
    case T_KEYS_CELL:
        return T_KEYS;
    case T_KEY_CELL:
        return T_TABLE_KEY;
    default:
        return T_VOID;
    }
}


/* Resolve a verified table SSA copy to its original owner identity. module/value
 * are borrowed and already passed dominance/type verification. Return the root
 * SSA index; the bounded walk never allocates or inspects runtime heap pointers. */
static int lease_owner(const FirModule *module, int value)
{
    int remaining = module->value_count;
    while (remaining-- > 0)
    {
        const FirInstruction *definition = &module->instructions[module->values[value].definition];
        if (definition->op != O_COPY)
        {
            break;
        }
        value = definition->a;
    }
    return value;
}


/* Update one reference-cell initialization vector using a verified instruction.
 * indices maps SSA cells to compact state bytes; state is caller-owned. check
 * enables load diagnostics in error/capacity. Return zero only for an unsafe
 * load. No VM object, allocator callback or runtime reference count is touched. */
static int reference_step(
    const FirInstruction *in, const int *indices, unsigned char *state, int check, char *error, size_t capacity)
{
    int cell = -1;
    if (in->op == O_REF_NIL)
    {
        state[indices[in->result]] = 0;
    }
    else if (in->op == O_REF_STORE)
    {
        cell = indices[in->a];
        if (cell >= 0)
        {
            state[cell] = 1;
        }
    }
    else if (check && in->op == O_REF_LOAD)
    {
        cell = indices[in->a];
        if (cell >= 0 && !state[cell])
        {
            return fail(error, capacity, "line %d: reference cell read before initialization", in->line);
        }
    }
    return 1;
}


/* Prove a store on every normal path to each load of a nil-created cell.
 * module/first/last/edge are borrowed verified CFG inputs; error/capacity receive
 * diagnostics. Return one after a descending must-analysis fixed point and a
 * separate ordered load check. Entry starts empty, other states start at top;
 * intersections handle joins/backedges and each ref.nil kills previous writes.
 * Own and free all temporary vectors on every path. No source-only facts or VM
 * heap pointers are trusted by this verifier, including for hand-authored FIR. */
static int reference_init_flow(const FirModule *module,
                               const int *first,
                               const int *last,
                               unsigned char edge[FIR_BLOCKS][FIR_BLOCKS],
                               char *error,
                               size_t capacity)
{
    int indices[FIR_LIMIT];
    unsigned char state[FIR_LIMIT];
    unsigned char *incoming = NULL;
    unsigned char *outgoing = NULL;
    int cells = 0;
    int index;
    int block;
    int changed;
    int ok = 0;
    size_t bytes;
    memset(indices, -1, sizeof(indices));
    for (index = 0; index < module->count; index++)
    {
        const FirInstruction *in = &module->instructions[index];
        if (!in->removed && in->op == O_REF_NIL)
        {
            indices[in->result] = cells++;
        }
    }
    if (!cells)
    {
        return 1;
    }
    bytes = (size_t)module->block_count * (size_t)cells;
    incoming = malloc(bytes);
    outgoing = malloc(bytes);
    if (!incoming || !outgoing)
    {
        fail(error, capacity, "reference initialization workspace allocation failed");
        goto done;
    }
    memset(incoming, 1, bytes);
    memset(outgoing, 1, bytes);
    do
    {
        changed = 0;
        for (block = 0; block < module->block_count; block++)
        {
            int predecessor;
            int found = 0;
            unsigned char *input = incoming + (size_t)block * cells;
            unsigned char *output = outgoing + (size_t)block * cells;
            memset(state, 1, (size_t)cells);
            if (block != module->instructions[0].block)
            {
                for (predecessor = 0; predecessor < module->block_count; predecessor++)
                {
                    if (edge[predecessor][block])
                    {
                        int cell;
                        found = 1;
                        for (cell = 0; cell < cells; cell++)
                        {
                            state[cell] &= outgoing[(size_t)predecessor * cells + cell];
                        }
                    }
                }
            }
            if (!found)
            {
                memset(state, 0, (size_t)cells);
            }
            memcpy(input, state, (size_t)cells);
            for (index = first[block]; index <= last[block]; index++)
            {
                const FirInstruction *in = &module->instructions[index];
                if (!in->removed)
                {
                    reference_step(in, indices, state, 0, error, capacity);
                }
            }
            if (memcmp(output, state, (size_t)cells))
            {
                memcpy(output, state, (size_t)cells);
                changed = 1;
            }
        }
    } while (changed);
    for (block = 0; block < module->block_count; block++)
    {
        memcpy(state, incoming + (size_t)block * cells, (size_t)cells);
        for (index = first[block]; index <= last[block]; index++)
        {
            const FirInstruction *in = &module->instructions[index];
            if (!in->removed && !reference_step(in, indices, state, 1, error, capacity))
            {
                goto done;
            }
        }
    }
    ok = 1;
done:
    free(incoming);
    free(outgoing);
    return ok;
}


/* Validate retained ownership on every normal CFG path of a verified module.
 * first/last and edge are borrowed validated block metadata. Each known block
 * has one exact incoming owner/depth vector; disagreeing joins/backedges fail.
 * Return zero with error/cap diagnostic on invalid flow or workspace exhaustion.
 * Temporary vectors are private C storage, freed on every path; no VM executes. */
static int lease_flow(const FirModule *module,
                      const int *first,
                      const int *last,
                      unsigned char edge[FIR_BLOCKS][FIR_BLOCKS],
                      char *error,
                      size_t cap)
{
    unsigned *incoming;
    unsigned depth[FIR_LIMIT] = {0};       /* Current block's canonical owner recursion counts. */
    unsigned char known[FIR_BLOCKS] = {0}; /* Blocks enqueued exactly once. */
    int queue[FIR_BLOCKS];                 /* FIFO of validated block IDs. */
    int head = 0;
    int tail = 0;
    int i;
    int result = 0;
    int has_leases = 0;
    size_t width = (size_t)module->value_count;
    for (i = 0; i < module->count; i++)
    {
        const FirInstruction *in = &module->instructions[i];
        if (!in->removed && (in->op == O_TABLE_LOCK || in->op == O_TABLE_UNLOCK))
        {
            has_leases = 1;
            break;
        }
    }
    if (!has_leases)
    {
        return 1;
    }
    incoming = calloc((size_t)module->block_count * width, sizeof(*incoming));
    if (!incoming)
    {
        return fail(error, cap, "cannot allocate table lease flow workspace");
    }
    queue[tail++] = module->instructions[0].block;
    known[queue[0]] = 1;
    while (head < tail)
    {
        int block = queue[head++];
        int next;
        memcpy(depth, incoming + (size_t)block * width, width * sizeof(*depth));
        for (i = first[block]; i <= last[block]; i++)
        {
            const FirInstruction *in = &module->instructions[i];
            if (in->removed)
            {
                continue;
            }
            if (in->op == O_TABLE_LOCK || in->op == O_TABLE_UNLOCK)
            {
                int owner = lease_owner(module, in->a);
                if (in->op == O_TABLE_LOCK)
                {
                    depth[owner]++;
                }
                else if (!depth[owner])
                {
                    fail(error, cap, "line %d: table unlock without matching lock", in->line);
                    goto done;
                }
                else
                {
                    depth[owner]--;
                }
            }
            if (in->op == O_RETURN)
            {
                int owner;
                for (owner = 0; owner < module->value_count; owner++)
                {
                    if (depth[owner])
                    {
                        fail(error, cap, "line %d: return with retained table ownership", in->line);
                        goto done;
                    }
                }
            }
        }
        for (next = 0; next < module->block_count; next++)
        {
            unsigned *state = incoming + (size_t)next * width;
            if (!edge[block][next])
            {
                continue;
            }
            if (known[next])
            {
                if (memcmp(state, depth, width * sizeof(*depth)))
                {
                    fail(error,
                         cap,
                         "block %s: inconsistent table ownership at join/backedge",
                         module->blocks[next].name);
                    goto done;
                }
            }
            else
            {
                memcpy(state, depth, width * sizeof(*depth));
                known[next] = 1;
                queue[tail++] = next;
            }
        }
    }
    result = 1;
done:
    free(incoming);
    return result;
}


/* EN: Count one bounded borrowed argument chain. Reject broken links.
 * RU: Подсчитать аргументы ограниченной заимствованной цепочки с проверкой звеньев. */
static int argument_count(const FirModule *module, int value)
{
    int count = 0;
    while (value >= 0 && count < FIR_AS_ARGUMENTS)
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
    return value < 0 ? count : -1;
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
            (value_type->type == T_ANY && producer != O_ABC_FUNCTION && producer != O_ABC_BOUND))
        {
            return 0;
        }
        value = item->b;
    }
    return 1;
}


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
        if ((unsigned)in->op > O_ABC_BOUND || (unsigned)in->type > T_AS_SLOT || in->block < 0 ||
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
                in->op == O_ABC_SET ||
                in->op == O_BIG_NEG || in->op == O_BIG_NOT || in->op == O_AS_LOCAL || in->op == O_AS_LOAD;
        binary = in->op == O_AS_MEMBER_GET || in->op == O_AS_MEMBER_PUT || in->op == O_AS_MEMBER_ARGS || in->op == O_I32_STORE || in->op == O_F64_STORE ||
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
                 in->op == O_AS_STORE || (in->op >= O_AS_LT && in->op <= O_AS_STRICT_EQ);
        optional_second = in->op == O_AS_MEMBER_CALL || in->op == O_AS_ARG ||
                          in->op == O_AS_CONSTRUCT || in->op == O_ABC_INVOKE;
        if ((in->op != O_RETURN && in->op != O_ABC_CALL && in->op != O_ABC_METHOD && in->op != O_ABC_INVOKE &&
                (in->a >= 0) != (unary || binary || optional_second)) ||
            (!optional_second && (in->b >= 0) != binary) ||
            (in->yes >= 0) != (in->op == O_IF || in->op == O_JUMP) || (in->no >= 0) != (in->op == O_IF) ||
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
               in->op != O_AS_STORE && in->op != O_ABC_SET && in->op != O_ABC_INVOKE))) != (in->result >= 0))
        {
            return fail(error, cap, "line %d: wrong result arity", in->line);
        }
        if (in->op == O_IF || in->op == O_JUMP || in->op == O_RETURN)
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
        case O_I64:
            expected = T_I64;
            break;
        case O_TABLE_NEW:
            expected = T_TABLE_BIG;
            break;
        case O_TABLE_INDEX:
            if (a != T_TABLE_BIG || (c != T_I64 && c != T_STRING && c != T_TABLE_KEY))
            {
                goto bad_type;
            }
            expected = T_TABLE_SLOT;
            break;
        case O_TO_INT:
            if (a != T_I64 && a != T_I32 && a != T_BOOL)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_BIG_SHL:
        case O_BIG_SHR:
            if (a != T_I64 || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_BIG_LT:
        case O_BIG_EQ:
            if (a != T_I64 || c != T_I64)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_BIG_ADD:
        case O_BIG_SUB:
        case O_BIG_MUL:
        case O_BIG_NEG:
        case O_BIG_DIV:
        case O_BIG_MOD:
        case O_BIG_AND:
        case O_BIG_OR:
        case O_BIG_XOR:
        case O_BIG_NOT:
            if (a != T_I64 || (in->op != O_BIG_NEG && in->op != O_BIG_NOT && c != T_I64))
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_TO_BIG:
        case O_TO_TEXT:
            if (a != T_BOOL && a != T_I32 && a != T_I64 && a != T_STRING && a != T_TABLE_KEY)
            {
                goto bad_type;
            }
            expected = in->op == O_TO_BIG ? T_I64 : T_STRING;
            break;
        case O_VALUE_TYPE:
            if (a != T_BOOL && a != T_I32 && a != T_I64 && a != T_STRING && a != T_TABLE_BIG && a != T_KEYS &&
                a != T_TABLE_KEY)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_KEYS_AT:
            if (a != T_KEYS || c != T_I64)
            {
                goto bad_type;
            }
            expected = T_TABLE_KEY;
            break;
        case O_TABLE_LOAD:
            if (a != T_TABLE_SLOT)
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_TABLE_HAS:
        case O_TABLE_DELETE:
            if (a != T_TABLE_SLOT)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_STRING_LEN:
            if (a != T_STRING)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_STRING_AT:
            if (a != T_STRING || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_STRING_LT:
        case O_STRING_EQ:
            if (a != T_STRING || c != T_STRING)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_STRING_CONCAT:
            if (a != T_STRING || c != T_STRING)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_STRING_SLICE:
            if (a != T_STRING || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_REF_NIL:
            if (reference_payload(in->type) == T_VOID)
            {
                goto bad_type;
            }
            expected = in->type;
            break;
        case O_REF_LOCAL:
            if (reference_payload(in->type) != a || a == T_VOID)
            {
                goto bad_type;
            }
            expected = in->type;
            break;
        case O_REF_LOAD:
            expected = reference_payload(a);
            if (expected == T_VOID)
            {
                goto bad_type;
            }
            break;
        case O_REF_STORE:
            if (reference_payload(a) != c || c == T_VOID)
            {
                goto bad_type;
            }
            break;
        case O_I32_LOCAL:
            expected = T_I32_SLOT;
            break;
        case O_F64_LOCAL:
            expected = T_F64_SLOT;
            break;
        case O_I32_LOAD:
        case O_F64_LOAD:
            if (a != (in->op == O_I32_LOAD ? T_I32_SLOT : T_F64_SLOT))
            {
                goto bad_type;
            }
            expected = in->op == O_I32_LOAD ? T_I32 : T_F64;
            break;
        case O_I32_STORE:
        case O_F64_STORE:
            if (a != (in->op == O_I32_STORE ? T_I32_SLOT : T_F64_SLOT) || c != (in->op == O_I32_STORE ? T_I32 : T_F64))
            {
                goto bad_type;
            }
            break;
        case O_BOOL_LOCAL:
            expected = T_BOOL_SLOT;
            break;
        case O_BOOL_LOAD:
            if (a != T_BOOL_SLOT)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_BIG_LOCAL:
            expected = T_BIG_SLOT;
            break;
        case O_BIG_LOAD:
            if (a != T_BIG_SLOT)
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_BIG_STORE:
            if (a != T_BIG_SLOT || c != T_I64)
            {
                goto bad_type;
            }
            break;
        case O_BOOL_STORE:
            if (a != T_BOOL_SLOT || c != T_BOOL)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_LOCK:
        case O_TABLE_UNLOCK:
            if (a != T_TABLE_BIG)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_STORE:
            if (a != T_TABLE_SLOT || c != T_I64)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_COUNT:
        case O_TABLE_LEN:
        case O_KEYS_LEN:
            if (a != (in->op == O_KEYS_LEN ? T_KEYS : T_TABLE_BIG))
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_BIG_RANGE:
            if (a != T_I64 || c != T_I64)
            {
                goto bad_type;
            }
            expected = T_BIG_RANGE;
            break;
        case O_STRING_CHAR_RANGE:
            if (a != T_STRING || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_STRING_RANGE;
            break;
        case O_RUNE_TEXT:
            if (a != T_I32)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_STRING_RANGE:
            if (a != T_STRING || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_STRING_RANGE;
            break;
        case O_STRING_SPLICE:
            if (a != T_STRING_RANGE || c != T_STRING)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_TABLE_RANGE:
            if (a != T_TABLE_BIG || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_TABLE_RANGE;
            break;
        case O_TABLE_SPLICE:
            if (a != T_TABLE_RANGE || c != T_TABLE_BIG)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_SLICE:
            if (a != T_TABLE_BIG || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_TABLE_BIG;
            break;
        case O_TABLE_KEYS:
            if (a != T_TABLE_BIG)
            {
                goto bad_type;
            }
            expected = T_KEYS;
            break;
        case O_I32:
            expected = T_I32;
            break;
        case O_F64:
            expected = T_F64;
            break;
        case O_BOOL:
            expected = T_BOOL;
            break;
        case O_STRING:
            expected = T_STRING;
            break;
        case O_COPY:
            if (a == T_I32_SLOT || a == T_F64_SLOT || a == T_BOOL_SLOT || a == T_BIG_SLOT || a == T_AS_ARGS ||
                a == T_AS_SLOT || reference_payload(a) != T_VOID)
            {
                goto bad_type;
            }
            expected = a;
            break;
        case O_BOOL_NOT:
        case O_BOOL_EQ:
            if (a != T_BOOL || (in->op == O_BOOL_EQ && c != T_BOOL))
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_I32_SHL:
        case O_I32_SHR:
        case O_I32_AND:
        case O_I32_OR:
        case O_I32_XOR:
        case O_I32_DIV:
        case O_I32_MOD:
            if (a != T_I32 || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_ADD:
        case O_SUB:
        case O_MUL:
        case O_LT:
        case O_EQ:
            if (a != T_I32 || c != T_I32)
            {
                goto bad_type;
            }
            expected = in->op >= O_LT ? T_BOOL : T_I32;
            break;
        case O_F64_EQ:
        case O_F64_LT:
        case O_F64_LE:
            if (a != T_F64 || c != T_F64)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_FADD:
        case O_FSUB:
        case O_FMUL:
        case O_FDIV:
            if (a != T_F64 || c != T_F64)
            {
                goto bad_type;
            }
            expected = T_F64;
            break;
        case O_AS_GLOBAL_GET:
        case O_AS_WORKER:
            expected = T_ANY;
            break;
        case O_AS_GLOBAL_SET:
        case O_AS_LOCAL_SET:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            break;
        case O_AS_MEMBER_SET:
            if (a != T_ANY || !c || c > T_ANY)
            {
                goto bad_type;
            }
            break;
        case O_AS_MEMBER_GET:
            if (a != T_ANY || !c || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_MEMBER_PUT:
            if (a != T_ANY || c != T_AS_ARGS || argument_count(m, in->b) != 2)
            {
                goto bad_type;
            }
            break;
        case O_AS_MEMBER_CALL:
            if (a != T_ANY || (in->b >= 0 && (!c || c > T_ANY)))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_ARG:
            if (!a || a > T_ANY || (abc && a != T_F64 && a != T_STRING && a != T_BOOL && a != T_ANY) ||
                (in->b >= 0 && c != T_AS_ARGS) || argument_count(m, in->result) < 1)
            {
                goto bad_type;
            }
            expected = T_AS_ARGS;
            break;
        case O_AS_MEMBER_ARGS:
            if (a != T_ANY || c != T_AS_ARGS || argument_count(m, in->b) < 1)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_CONSTRUCT:
            if (a != T_ANY || (in->b >= 0 && (c != T_AS_ARGS || argument_count(m, in->b) < 1)))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_LOCAL:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            expected = T_AS_SLOT;
            break;
        case O_AS_STORE:
            if (a != T_AS_SLOT || !c || c > T_ANY)
            {
                goto bad_type;
            }
            break;
        case O_AS_LOAD:
            if (a != T_AS_SLOT)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_LT:
        case O_AS_GT:
        case O_AS_LE:
        case O_AS_GE:
        case O_AS_EQ:
        case O_AS_STRICT_EQ:
            if (!a || !c || a > T_ANY || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_ASADD:
            if (!a || !c || a > T_ANY || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_MOD:
        case O_AS_BITAND:
        case O_AS_BITOR:
        case O_AS_BITXOR:
        case O_AS_SHL:
        case O_AS_SHR:
        case O_AS_USHR:
            if (!a || !c || a > T_ANY || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_F64;
            break;
        case O_ABC_FUNCTION:
        case O_ABC_BOUND:
            if (!abc || !(in->op == O_ABC_FUNCTION ? fir_abc_name(in->text) : fir_abc_member_name(in->text)))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_NUMBER:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            expected = T_F64;
            break;
        case O_AS_TO_BOOLEAN:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_CHANNEL:
            if (!m->channels)
            {
                return fail(error, cap, "channels require requires flashvm.channels");
            }
            expected = T_CHANNEL;
            break;
        case O_RECV:
            if (a != T_CHANNEL || !m->channels)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_SEND:
            if (a != T_CHANNEL || c < T_I32 || c > T_ANY || !m->channels)
            {
                goto bad_type;
            }
            break;
        case O_CLOSE:
            if (a != T_CHANNEL || !m->channels)
            {
                goto bad_type;
            }
            break;
        case O_TRACE:
            if (!a || a == T_CHANNEL || a >= T_TABLE_BIG)
            {
                goto bad_type;
            }
            break;
        case O_IF:
            if (a != T_BOOL)
            {
                goto bad_type;
            }
            break;
        case O_ABC_PARAM:
            if (!abc || in->integer < 1 || in->integer > FIR_AS_ARGUMENTS)
            {
                goto bad_type;
            }
            expected = in->type == T_ANY ? T_ANY : T_F64;
            break;
        case O_ABC_CALL:
        case O_ABC_METHOD:
            if (!abc || !(in->op == O_ABC_CALL ? fir_abc_name(in->text) : fir_abc_member_name(in->text)) ||
                (in->a >= 0 && (a != T_AS_ARGS || argument_count(m, in->a) < 1 ||
                    !abc_argument_types(m, in->a, 0))))
            {
                goto bad_type;
            }
            expected = T_F64;
            break;
        case O_ABC_GET:
        case O_ABC_SET:
        {
            const FirAbcMember *member = fir_abc_member(in->text);
            const unsigned operation = in->op == O_ABC_GET ? FIR_ABC_READ : FIR_ABC_WRITE;
            const FirType type = member ? member->result : T_F64;
            if (!abc || !(member ? (member->flags & operation) != 0 : fir_abc_member_name(in->text)) ||
                (in->op == O_ABC_SET && a != type))
            {
                goto bad_type;
            }
            expected = in->op == O_ABC_GET ? type : T_VOID;
            break;
        }
        case O_ABC_INVOKE:
        {
            const FirAbcMember *member = fir_abc_member(in->text);
            const int count = in->b < 0 || c == T_AS_ARGS ? argument_count(m, in->b) : -1;
            const unsigned flags = member ? member->flags : 0;
            if (!abc || count < 0 || !abc_argument_types(m, in->b, flags) ||
                (in->a >= 0) != ((flags & FIR_ABC_GRAPHICS) != 0))
            {
                goto bad_type;
            }
            if (!(member ? (flags & FIR_ABC_INVOKE) && fir_abc_arity(member, (unsigned)count) :
                  fir_abc_member_name(in->text) ||
                    (!strcmp(in->text, FIR_ABC_SUPER_OPERAND) && count > 0)))
            {
                goto bad_type;
            }
            if (in->a >= 0)
            {
                const FirInstruction *receiver = &m->instructions[m->values[in->a].definition];
                if (receiver->op != O_ABC_GET || strcmp(receiver->text, "graphics"))
                {
                    goto bad_type;
                }
            }
            break;
        }
        case O_RETURN:
            if (a != T_VOID && !(abc && a == T_F64) && (!m->avm1_frame || a > T_ANY))
            {
                goto bad_type;
            }
            break;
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


/* Verify the borrowed module and perform a bounded topological walk of its live CFG.
 * error/cap receive an optional diagnostic; no IR or parser state is changed and no heap is acquired. */
int fir_acyclic(FirModule *module, char *error, size_t cap)
{
    unsigned char edges[FIR_BLOCKS][FIR_BLOCKS] = {{0}};
    int incoming[FIR_BLOCKS] = {0};
    int queue[FIR_BLOCKS];
    int begin = 0;
    int end = 0;
    int i;
    if (!error)
    {
        cap = 0;
    }
    if (!fir_verify(module, error, cap))
    {
        return 0;
    }
    for (i = 0; i < module->count; ++i)
    {
        const FirInstruction *in = &module->instructions[i];
        int targets[2] = {in->yes, in->no};
        int j;
        if (in->removed)
        {
            continue;
        }
        for (j = 0; j < 2; ++j)
        {
            int target = targets[j];
            if (target >= 0 && !edges[in->block][target])
            {
                edges[in->block][target] = 1;
                incoming[target]++;
            }
        }
    }
    for (i = 0; i < module->block_count; ++i)
    {
        if (!incoming[i])
        {
            queue[end++] = i;
        }
    }
    while (begin < end)
    {
        int block = queue[begin++];
        for (i = 0; i < module->block_count; ++i)
        {
            if (edges[block][i] && --incoming[i] == 0)
            {
                queue[end++] = i;
            }
        }
    }
    return end == module->block_count ? 1 : fail(error, cap, "CFG contains a cycle");
}


/* Escape a decoded string into canonical, reparsable FIR spelling. */
static void quoted(FILE *out, const char *text)
{
    const unsigned char *s = (const unsigned char *)text;
    fputc('"', out);
    for (; *s; ++s)
    {
        if (*s == '\n')
        {
            fputs("\\n", out);
        }
        else if (*s == '\r')
        {
            fputs("\\r", out);
        }
        else if (*s == '\t')
        {
            fputs("\\t", out);
        }
        else
        {
            if (*s == '\\' || *s == '"')
            {
                fputc('\\', out);
            }
            fputc(*s, out);
        }
    }
    fputc('"', out);
}


/* Emit live instructions in stable input order, retaining original line notes. */
int fir_print(FILE *out, const FirModule *m)
{
    int i, previous = -1;
    fprintf(out, "FIR 1.0\nmodule %s\n", m->module);
    if (m->source_language)
    {
        static const char *const languages[] = {"", "as1", "as2", "as3", "limbo"};
        fprintf(out,
                "source_language %s\nsource_semantics %s\n",
                languages[m->source_language],
                m->source_semantics == FIR_LIMBO_I32      ? "limbo_i32"
                : m->source_semantics == FIR_LIMBO_TABLES ? "limbo_tables"
                : m->source_semantics == FIR_LIMBO_REAL   ? "limbo_real"
                : m->source_semantics == FIR_ABC_PROJECT  ? "abc_project"
                                                          : "avm1_numeric");
    }
    if (m->avm1_method[0])
    {
        fprintf(out, "source_entry %s %s", m->avm1_asinc ? "avm1_asinc" : "avm1_method", m->avm1_method);
        for (unsigned p = 0; p < m->avm1_parameter_count; ++p)
        {
            fprintf(out, " %s", m->avm1_parameters[p]);
        }
        fputc('\n', out);
    }
    else if (m->avm1_frame)
    {
        fputs("source_entry avm1_frame\n", out);
    }
    if (m->avm1_capture_count)
    {
        fputs("source_captures", out);
        for (unsigned p = 0; p < m->avm1_capture_count; ++p)
        {
            fprintf(out, " %s", m->avm1_captures[p]);
        }
        fputc('\n', out);
    }
    for (unsigned p = 0; p < m->avm1_worker_count; ++p)
    {
        const FirAvm1Worker *worker = &m->avm1_workers[p];
        fprintf(out, "source_worker %s\n", worker->name);
        const unsigned char *data = m->avm1_worker_text + worker->start;
        for (size_t at = 0; at < worker->size;)
        {
            size_t size = worker->size - at < 120 ? worker->size - at : 120;
            while (at + size < worker->size && (data[at + size] & 0xc0) == 0x80)
            {
                ++size;
            }
            char part[124];
            if (size >= sizeof(part))
            {
                return 0;
            }
            memcpy(part, data + at, size);
            part[size] = 0;
            quoted(out, part);
            fputc('\n', out);
            at += size;
        }
    }
    if (m->channels)
    {
        fputs("requires flashvm.channels\n", out);
    }
    fputs("func @main() -> void {\n", out);
    for (i = 0; i < m->count; ++i)
    {
        const FirInstruction *in = &m->instructions[i];
        if (in->removed)
        {
            continue;
        }
        if (in->block != previous)
        {
            fprintf(out, "%s:\n", m->blocks[in->block].name);
            previous = in->block;
        }
        fputs("    ", out);
        if (in->result >= 0)
        {
            fprintf(out, "%s: %s = ", m->values[in->result].name, fir_type_spelling(in->type));
        }
        fputs(in->op == O_AS_WORKER && in->integer ? (in->integer == 1 ? "as.block" : "as.function") :
            ops[in->op], out);
        if (in->op == O_I64)
        {
            fprintf(out, " %" PRId64, in->big);
        }
        else if (in->op == O_I32 || in->op == O_ABC_PARAM)
        {
            fprintf(out, " %ld", (long)in->integer);
        }
        else if (in->op == O_F64)
        {
            fprintf(out, " %.17g", in->real);
        }
        else if (in->op == O_BOOL)
        {
            fprintf(out, " %s", in->integer ? "true" : "false");
        }
        else if (in->op == O_AS_WORKER)
        {
            fprintf(out, " %s", in->text);
        }
        else if (in->op == O_AS_GLOBAL_GET || in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET || in->op == O_AS_MEMBER_SET ||
                 in->op == O_AS_MEMBER_CALL || in->op == O_AS_MEMBER_ARGS)
        {
            fputc(' ', out);
            if (in->op == O_AS_MEMBER_SET || in->op == O_AS_MEMBER_CALL || in->op == O_AS_MEMBER_ARGS)
            {
                fprintf(out, "%s, ", m->values[in->a].name);
            }
            quoted(out, in->text);
            if (in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET || in->b >= 0)
            {
                fprintf(out, ", %s", m->values[in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET ? in->a : in->b].name);
            }
        }
        else if (in->op == O_STRING || in->op >= O_ABC_CALL)
        {
            fputc(' ', out);
            if (in->op == O_ABC_INVOKE && in->a >= 0)
            {
                fprintf(out, "%s, ", m->values[in->a].name);
            }
            quoted(out, in->text);
            const int value = in->op == O_ABC_INVOKE ? in->b : in->a;
            if (value >= 0)
            {
                fprintf(out, ", %s", m->values[value].name);
            }
        }
        else
        {
            if (in->a >= 0)
            {
                fprintf(out, " %s", m->values[in->a].name);
            }
            if (in->b >= 0)
            {
                fprintf(out, ", %s", m->values[in->b].name);
            }
            if (in->yes >= 0)
            {
                fprintf(out, in->a >= 0 ? ", %s" : " %s", m->blocks[in->yes].name);
            }
            if (in->no >= 0)
            {
                fprintf(out, ", %s", m->blocks[in->no].name);
            }
        }
        fprintf(out, " // input line %d\n", in->line);
    }
    fputs("}\n", out);
    return !ferror(out);
}

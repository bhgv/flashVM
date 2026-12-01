/* Copyright (c) 2026 bhgv
 * EN: Lower validated child FIR bodies at their actual AVM1 definition site.
 * RU: Понизить проверенные дочерние тела FIR в месте определения AVM1.
 */

#define FIR_AVM1_WORKER_DEPTH 4U /* Maximum nesting of verified worker units. */

static int emit_actions(Bytes *, FirModule *, unsigned, char *, size_t);


/* EN: Verify and emit the referenced child in private staging storage.
 * RU: Проверить и выдать указанное дочернее тело в закрытом буфере. */
static int emit_worker(Bytes *actions, FirModule *parent, const FirInstruction *instruction,
                       unsigned depth, char *error, size_t capacity)
{
    if (depth >= FIR_AVM1_WORKER_DEPTH)
    {
        snprintf(error, capacity, "inline AVM1 workers nested too deeply");
        return 0;
    }
    unsigned index = 0;
    while (index < parent->avm1_worker_count && strcmp(parent->avm1_workers[index].name, instruction->text))
    {
        ++index;
    }
    if (index == parent->avm1_worker_count)
    {
        snprintf(error, capacity, "missing inline AVM1 body");
        return 0;
    }
    const FirAvm1Worker *worker = &parent->avm1_workers[index];
    FirModule *body = malloc(sizeof(*body));
    if (!body)
    {
        snprintf(error, capacity, "cannot allocate inline AVM1 body");
        return 0;
    }
    int ok = fir_parse_bytes(parent->avm1_worker_text + worker->start, worker->size, body, error, capacity) &&
        fir_object_admit(body, error, capacity);
    if (ok && (!body->avm1_method[0] || body->avm1_asinc != (instruction->integer != 2) ||
        (instruction->integer == 1 && body->avm1_parameter_count)))
    {
        snprintf(error, capacity, "inline AVM1 body requires a valid detached entry");
        ok = 0;
    }
    if (ok)
    {
        if (body->avm1_asinc && body->avm1_capture_count)
        {
            capture_names(actions, body);
        }
        size_t first;
        size_t definition = define_begin(actions, body, &first);
        ok = emit_actions(actions, body, depth + 1, error, capacity);
        if (ok && !define_end(actions, definition, first))
        {
            snprintf(error, capacity, "inline AVM1 function exceeds its action size limit");
            ok = 0;
        }
        if (ok && instruction->integer == 2)
        {
            annotate_function(actions, body);
        }
        else if (ok)
        {
            dispatch_worker(actions, body, instruction->integer);
        }
    }
    free(body);
    return ok;
}

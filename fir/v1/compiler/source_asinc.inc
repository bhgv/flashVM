/* Copyright (c) 2026 bhgv
 * EN: Split an asinc method into a private worker entry and an Async.run launcher.
 * RU: Разделить метод asinc на закрытое тело задачи и запуск через Async.run.
 */


/* EN: Record a method by index across reallocation of the declaration table.
 * RU: Хранить индекс метода при перераспределении таблицы деклараций. */
typedef struct AsincMethod
{
    size_t index;              /* Authored declaration index. / Индекс исходной декларации. */
    SourceMark at;             /* Prefix source span. / Координаты префикса. */
    struct AsincMethod *next;  /* Owned next mark. / Следующая метка списка. */
} AsincMethod;

static AsincMethod *asinc_methods; /* Marks owned by the active serial source translation. */


/* EN: Release all pending marks on parser success or failure.
 * RU: Освободить все метки при завершении разбора с любым результатом. */
static void dispose_asinc_methods(void)
{
    while (asinc_methods)
    {
        AsincMethod *next = asinc_methods->next;
        free(asinc_methods);
        asinc_methods = next;
    }
}


/* EN: Check the active signature at the asinc keyword before closing its authored body.
 * RU: Проверить текущую сигнатуру по позиции asinc перед завершением её тела. */
void source_class_asinc(SourceMark at)
{
    if (!method || method->accessor != FIR_ABC_ACCESSOR_NONE)
    {
        reject(at, "asinc requires an ordinary AS3 method");
        return;
    }
    if (method->parameters + (method->rest_parameter != 0) >= FIR_AS_ARGUMENTS)
    {
        reject(at, "asinc forwards up to seven parameters, including its rest Array");
        return;
    }
    AsincMethod *mark = malloc(sizeof(*mark));
    if (!mark)
    {
        source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 asinc method");
        return;
    }
    mark->index = (size_t)(method - document->members);
    mark->at = at;
    mark->next = asinc_methods;
    asinc_methods = mark;
}


/* EN: Open owned launcher FIR for an authored signature, invoking the private worker
 * by name in owner. The separate worker body retains its original result type.
 * RU: Открыть FIR запуска для исходной сигнатуры и вызвать закрытое тело в owner.
 * Отдельное тело задачи сохраняет исходный тип результата. */
static FILE *asinc_launcher(const char *owner, const char *worker, const FirAbcClassMember *signature)
{
    FILE *body = fir_temporary();
    if (!body)
    {
        return NULL;
    }
    fputs("FIR 1.0\nmodule @project\nsource_language as3\nsource_semantics abc_project\n"
          "func @main() -> void {\n^entry:\n"
          "    %async: any = as.global_get \"flashvm.Async\"\n", body);
    if (signature->static_member)
    {
        fprintf(body, "    %%owner: any = as.global_get \"%s\"\n"
                      "    %%worker: any = abc.static_get %%owner, \"%s\"\n", owner, worker);
    }
    else
    {
        fprintf(body, "    %%worker: any = abc.bound \"%s\"\n", worker);
    }
    for (unsigned i = 0; i < signature->parameters; ++i)
    {
        const char *type = fir_abc_parameter_value(signature->parameter_types[i].kind) == T_F64 ? "f64" : "any";
        fprintf(body, "    %%p%u: %s = abc.param %u\n", i, type, i + 1U);
    }
    const unsigned forwarded = signature->parameters + (signature->rest_parameter != 0);
    if (signature->rest_parameter)
    {
        fprintf(body, "    %%p%u: any = abc.param %u\n", forwarded - 1U, forwarded);
    }
    for (unsigned i = forwarded; i > 0; --i)
    {
        fprintf(body, "    %%a%u: as.args = as.arg %%p%u", i, i - 1U);
        if (i < forwarded)
        {
            fprintf(body, ", %%a%u", i + 1U);
        }
        fputc('\n', body);
    }
    fputs("    %a0: as.args = as.arg %worker", body);
    if (forwarded)
    {
        fputs(", %a1", body);
    }
    fputs("\n    %task: any = as.member_call_args %async, \"run\", %a0\n    return %task\n}\n", body);
    if (fflush(body) || ferror(body))
    {
        fclose(body);
        return NULL;
    }
    return body;
}


/* EN: After all authored declarations are known, move marked bodies into private
 * traits with unused names and preserve the original names for Task launchers.
 * RU: После чтения деклараций перенести отмеченные тела в закрытые члены
 * со свободными именами и сохранить исходные имена для запуска Task. */
void source_class_asinc_finalize(const char *owner)
{
    for (const AsincMethod *mark = asinc_methods; mark; mark = mark->next)
    {
        const FirAbcClassMember signature = document->members[mark->index];
        const SourceMark at = mark->at;
        char name[FIR_TEXT];
        /* Dollar signs are admitted in ABC names, outside this source scanner's alphabet. */
        snprintf(name, sizeof(name), "$asinc$%lu", (unsigned long)mark->index);
        FILE *launcher = asinc_launcher(owner, name, &signature);
        if (!launcher)
        {
            source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 asinc launcher");
            return;
        }
        FirAbcClassMember *worker = declare(name, FIR_ABC_PRIVATE, signature.static_member, FIR_ABC_ACCESSOR_NONE, at);
        if (!worker)
        {
            fclose(launcher);
            return;
        }
        *worker = signature;
        strcpy(worker->name, name);
        worker->visibility = FIR_ABC_PRIVATE;
        worker->final_member = 0;
        worker->override_member = 0;
        if (signature.rest_parameter)
        {
            /* The launcher has already packed the tail at this same register. */
            worker->rest_parameter = 0;
            worker->parameter_types[worker->parameters++] = (FirAbcType){T_ABC_CLASS, "Array"};
        }
        FirAbcClassMember *original = &document->members[mark->index];
        original->body = launcher;
        original->type = (FirAbcType){T_ABC_CLASS, "flashvm.Task"};
    }
}

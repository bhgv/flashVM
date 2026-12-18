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
    FirTaskCaptures captures;  /* Optional anonymous launcher capture layout. / Схема захватов анонимного запуска. */
    int anonymous;             /* Launcher is a nested ABC function. / Запуск реализован как вложенная функция ABC. */
    struct AsincMethod *next;  /* Owned next mark. / Следующая метка списка. */
} AsincMethod;

static AsincMethod *asinc_methods; /* Marks owned by the active serial source translation. */


/* EN: Write the stable private worker name for the source declaration index into name.
 * RU: Записать в name устойчивое закрытое имя рабочего метода по индексу декларации. */
static void asinc_worker_name(size_t index, char name[FIR_TEXT])
{
    /* Dollar signs are admitted in ABC names, outside this source scanner's alphabet. */
    snprintf(name, FIR_TEXT, "$asinc$%lu", (unsigned long)index);
}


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


/* EN: Check the active signature and copy any anonymous launcher capture layout.
 * RU: Проверить текущую сигнатуру и скопировать схему захвата анонимного запуска. */
static void mark_asinc_method(SourceMark at, const FirTaskCaptures *captures)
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
    mark->anonymous = captures != NULL;
    if (captures)
    {
        mark->captures = *captures;
    }
    else
    {
        mark->captures.count = 0;
        mark->captures.bound = 0;
    }
    mark->next = asinc_methods;
    asinc_methods = mark;
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
void source_class_asinc(SourceMark at)
{
    mark_asinc_method(at, NULL);
}


/* EN: Read the retained cells into one fresh snapshot after applying the call's defaults.
 * RU: Прочитать удерживаемые ячейки в новый снимок после применения умолчаний вызова. */
static void launcher_snapshot(FILE *body, const FirTaskCaptures *captures, unsigned parameter)
{
    if (captures->bound)
    {
        fputs("    %cells_index: f64 = const.f64 0\n"
              "    %captures: any = as.member_get %environment, %cells_index\n", body);
    }
    else
    {
        fputs("    %captures: any = abc.task_captures\n", body);
    }
    fputs("    %missing: any = abc.nullish \"undefined\"\n"
          "    %value_name: string = const.string \"value\"\n", body);
    for (unsigned i = 0; i < captures->count; ++i)
    {
        const FirTaskCapture capture = captures->slots[i];
        if (capture != FIR_TASK_CAPTURE_UNUSED)
        {
            fprintf(body, "    %%index%u: f64 = const.f64 %u\n"
                          "    %%item%u: any = as.member_get %%captures, %%index%u\n", i, i, i, i);
        }
        if (capture == FIR_TASK_CAPTURE_REF)
        {
            fprintf(body, "    %%value%u: any = as.member_get %%item%u, %%value_name\n", i, i);
        }
        fprintf(body, "    %%capture%u: as.args = as.arg ", i);
        if (capture == FIR_TASK_CAPTURE_UNUSED)
        {
            fputs("%missing", body);
        }
        else
        {
            fprintf(body, "%%%s%u", capture == FIR_TASK_CAPTURE_REF ? "value" : "item", i);
        }
        if (i)
        {
            fprintf(body, ", %%capture%u", i - 1U);
        }
        fputc('\n', body);
    }
    fprintf(body, "    %%p%u: any = abc.array_literal (%%capture%u)\n", parameter, captures->count - 1U);
}


/* EN: Invoke Async.run through apply so a capture argument fits alongside all authored formals.
 * RU: Вызвать Async.run через apply, чтобы захват поместился рядом со всеми исходными параметрами. */
static void launch_captured(FILE *body, unsigned forwarded)
{
    fputs("    %arg0: as.args = as.arg %worker\n", body);
    for (unsigned i = 0; i < forwarded; ++i)
    {
        fprintf(body, "    %%arg%u: as.args = as.arg %%p%u, %%arg%u\n", i + 1U, i, i);
    }
    fprintf(body, "    %%args: any = abc.array_literal (%%arg%u)\n", forwarded);
    fputs("    %name: string = const.string \"run\"\n"
          "    %run: any = as.member_get %async, %name\n"
          "    %array_arg: as.args = as.arg %args\n"
          "    %apply_args: as.args = as.arg %async, %array_arg\n"
          "    %task: any = as.member_call_args %run, \"apply\", %apply_args\n", body);
}


/* EN: Open owned launcher FIR for an authored signature, invoking the private worker
 * by name in owner. The separate worker body retains its original result type.
 * RU: Открыть FIR запуска для исходной сигнатуры и вызвать закрытое тело в owner.
 * Отдельное тело задачи сохраняет исходный тип результата. */
static FILE *asinc_launcher(const char *owner, const char *worker, const FirAbcClassMember *signature,
    const FirTaskCaptures *captures)
{
    FILE *body = fir_temporary();
    if (!body)
    {
        return NULL;
    }
    fputs("FIR 1.0\nmodule @project\nsource_language as3\nsource_semantics abc_project\n"
          "func @main() -> void {\n^entry:\n"
          "    %async: any = as.global_get \"flashvm.Async\"\n", body);
    if (captures->bound)
    {
        fputs("    %environment: any = abc.task_captures\n"
              "    %worker_index: f64 = const.f64 1\n"
              "    %worker: any = as.member_get %environment, %worker_index\n", body);
    }
    else if (signature->static_member)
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
    if (captures->count)
    {
        launcher_snapshot(body, captures, forwarded);
        launch_captured(body, forwarded + 1U);
    }
    else
    {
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
        fputs("\n    %task: any = as.member_call_args %async, \"run\", %a0\n", body);
    }
    fputs("    return %task\n}\n", body);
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
        asinc_worker_name(mark->index, name);
        FILE *launcher = asinc_launcher(owner, name, &signature, &mark->captures);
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
        worker->metadata = (FirAbcMetadataRange){0}; /* The authored launcher keeps the annotations. */
        worker->defaults.count = 0; /* The launcher applies defaults before forwarding. */
        if (signature.rest_parameter)
        {
            /* The launcher has already packed the tail at this same register. */
            worker->rest_parameter = 0;
            worker->parameter_types[worker->parameters++] = (FirAbcType){T_ABC_CLASS, "Array"};
        }
        if (mark->captures.count)
        {
            worker->parameter_types[worker->parameters++].kind = T_ANY;
        }
        FirAbcClassMember *original = &document->members[mark->index];
        original->body = launcher;
        original->type = (FirAbcType){T_ABC_CLASS, "flashvm.Task"};
        original->closure_member = mark->anonymous;
    }
}

/* Copyright (c) 2026 bhgv
 * EN: Stage task bodies as private methods while the owning class is parsed.
 * RU: Подготавливать тела задач в закрытых методах при разборе класса.
 */

static size_t task_parent;        /* Owner member index plus one, or zero for the constructor. */
static int task_anonymous;        /* Return a callable launcher for an anonymous function. */
static SourceMark task_mark;      /* Source coordinates of the active asinc prefix. */
static SourceMark task_owner_at;  /* Source coordinates of the enclosing method. */


/* EN: Clear the serial parse's active task mark before switching source units.
 * RU: Сбросить метку текущей задачи перед переключением исходника. */
static void reset_tasks(void)
{
    task_mark.length = 0;
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_class_task_begin(int anonymous, SourceMark at)
{
    if (!document || !entry || task_mark.length || (method && method->initializer))
    {
        reject(at, "asinc bodies require an AS3 class method or constructor outside another task body");
        return 0;
    }
    const size_t parent = method ? (size_t)(method - document->members) + 1U : 0U;
    const SourceMark owner_at = member_mark;
    char name[FIR_TEXT];
    snprintf(name, sizeof(name), "$task$%lu", (unsigned long)document->count);
    FirAbcClassMember *worker = declare(name, FIR_ABC_PRIVATE, 1, FIR_ABC_ACCESSOR_NONE, at);
    method = parent ? &document->members[parent - 1U] : NULL;
    member_mark = owner_at;
    if (!worker)
    {
        return 0;
    }
    worker->body = fir_temporary();
    if (!worker->body)
    {
        source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 task worker");
        return 0;
    }
    if (!source_task_body_begin(worker->body, at))
    {
        return 0;
    }
    task_parent = parent;
    task_anonymous = anonymous;
    task_mark = at;
    task_owner_at = owner_at;
    method = worker;
    member_mark = at;
    method->type.kind = T_ANY;
    if (!anonymous)
    {
        method->parameters = 1U;
        method->parameter_types[0].kind = T_ANY;
    }
    return 1;
}


/* EN: Emit a private factory whose newfunction captures exactly one retained Array.
 * RU: Выпустить закрытую фабрику, чьё newfunction захватывает один удерживаемый массив. */
static int task_factory(const char *launcher, int snapshot, SourceMark at)
{
    char name[FIR_TEXT];
    snprintf(name, sizeof(name), "$factory$%lu", (unsigned long)document->count);
    const size_t parent = method ? (size_t)(method - document->members) + 1U : 0U;
    FirAbcClassMember *factory = declare(name, FIR_ABC_PRIVATE, 1, FIR_ABC_ACCESSOR_NONE, at);
    method = parent ? &document->members[parent - 1U] : NULL;
    if (!factory)
    {
        return 0;
    }
    factory->body = fir_temporary();
    if (!factory->body)
    {
        source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot stage AS3 task closure factory");
        return 0;
    }
    factory->parameters = 1U;
    factory->parameter_types[0].kind = T_ANY;
    factory->type = (FirAbcType){T_ABC_CLASS, "Function"};
    factory->closure_factory = 1;
    fprintf(factory->body, "FIR 1.0\nmodule @project\nsource_language as3\nsource_semantics abc_project\n"
        "func @main() -> void {\n^entry:\n"
        "    %%captures: any = abc.param 1\n"
        "    %%closure: any = abc.task_closure \"%s\", %%captures\n    return %%closure\n}\n", launcher);
    if (fflush(factory->body) || ferror(factory->body))
    {
        source_error(FIR_DIAG_RESOURCE, 0, at.offset, at.length, "cannot write AS3 task closure factory");
        return 0;
    }
    const int receiver = source_abc_class_value(source_project_exported_name());
    return source_abc_static_call(receiver, name, &snapshot, 1, 0);
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_class_task_end(int statement, SourceMark at)
{
    const FirAbcClassMember *worker = method;
    FirTaskCaptures captures = {0};
    const unsigned slot = task_anonymous ? worker->parameters + (worker->rest_parameter != 0) + 1U : 1U;
    const int snapshot = source_task_body_end(worker->type.kind, slot, task_anonymous ? &captures : NULL, at);
    if (task_anonymous)
    {
        mark_asinc_method(task_mark, &captures);
    }
    method = task_parent ? &document->members[task_parent - 1U] : NULL;
    member_mark = task_owner_at;
    const SourceMark prefix = task_mark;
    task_mark.length = 0;
    if (source_failed())
    {
        return 0;
    }
    if (task_anonymous)
    {
        char launcher[FIR_TEXT];
        strcpy(launcher, worker->name);
        return task_factory(launcher, snapshot, prefix);
    }
    const int receiver = source_abc_class_value(source_project_exported_name());
    const int callable = source_abc_static_read(receiver, worker->name);
    return source_abc_launch(callable, &snapshot, 1, statement, prefix);
}

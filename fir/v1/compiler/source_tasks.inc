/* Copyright (c) 2026 bhgv
 * EN: Stage nested closure and task bodies while parsing their owning class.
 * RU: Подготавливать тела вложенных замыканий и задач при разборе класса.
 */

/* EN: Save the enclosing class method by index across nested declarations and reallocations.
 * RU: Сохранить индекс метода при вложенных объявлениях и перераспределении таблицы. */
typedef struct
{
    size_t parent;       /* Owner member index plus one, or zero for the constructor. / Индекс метода владельца. */
    SourceMark at;       /* Source span of the body prefix. / Позиция префикса тела. */
    SourceMark owner_at; /* Source span of the enclosing method. / Позиция внешнего метода. */
    FirAs3NestedKind kind; /* Whether the nested body runs directly or as a task. */
    int receiver;       /* The body needs a bound instance receiver. / Телу нужен экземпляр. */
    int self;           /* Temporary name binding of a recursive closure, or -1. */
} ClassTask;

static ClassTask tasks[FIR_TASK_DEPTH_LIMIT]; /* Active task declarations, outermost first. / Вложенные объявления задач. */
static unsigned task_depth;                  /* Initialized prefix. / Инициализированный префикс. */


/* EN: Drop task declaration metadata before switching source units.
 * RU: Сбросить метаданные задач перед переключением исходника. */
static void reset_tasks(void)
{
    task_depth = 0;
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_class_use_receiver(void)
{
    if (method && method->static_member)
    {
        return 0;
    }
    if (task_depth)
    {
        tasks[task_depth - 1U].receiver = 1;
    }
    return 1;
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_class_nested_begin(FirAs3NestedKind kind, int self, SourceMark at)
{
    if (!document || !entry || (method && method->initializer))
    {
        reject(at, kind == FIR_AS3_CLOSURE ? "closures require an AS3 class method or constructor" :
               "asinc bodies require an AS3 class method or constructor");
        return 0;
    }
    if (task_depth == FIR_TASK_DEPTH_LIMIT)
    {
        reject(at, kind == FIR_AS3_CLOSURE ? "AS3 closure nesting limit exceeded" : "AS3 task nesting limit exceeded");
        return 0;
    }
    const size_t parent = method ? (size_t)(method - document->members) + 1U : 0U;
    const SourceMark owner_at = member_mark;
    const int static_member = kind == FIR_AS3_CLOSURE || (method && method->static_member);
    char name[FIR_TEXT];
    snprintf(name, sizeof(name), "%s%lu", kind == FIR_AS3_CLOSURE ? "$closure$" : "$task$",
             (unsigned long)document->count);
    FirAbcClassMember *worker = declare(name, FIR_ABC_PRIVATE, static_member, FIR_ABC_ACCESSOR_NONE, at);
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
    if (self >= 0)
    {
        self = source_closure_self(self);
        if (self < 0)
        {
            return 0;
        }
    }
    if (!source_task_body_begin(worker->body, at, kind == FIR_AS3_CLOSURE, self))
    {
        return 0;
    }
    tasks[task_depth++] = (ClassTask){parent, at, owner_at, kind, 0, self};
    method = worker;
    member_mark = at;
    method->type.kind = T_ANY;
    if (kind == FIR_AS3_TASK_BLOCK)
    {
        method->parameters = 1U;
        method->parameter_types[0].kind = T_ANY;
    }
    return 1;
}


/* EN: Emit a private factory capturing one retained Array. A bound closure keeps its receiver's method with the cells.
 * RU: Выпустить закрытую фабрику с одним массивом захвата. Связанное замыкание хранит метод рядом с ячейками. */
static int task_factory(const char *launcher, size_t index, int snapshot, int bound, SourceMark at)
{
    if (bound)
    {
        char worker[FIR_TEXT];
        asinc_worker_name(index, worker);
        const int entry = source_abc_bound(worker);
        int list = source_abc_literal_item(-1, snapshot);
        list = source_abc_literal_item(list, entry);
        snapshot = source_abc_literal_value(list, -1, 1);
    }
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
int source_class_nested_end(int statement, SourceMark at)
{
    const ClassTask frame = tasks[--task_depth];
    FirAbcClassMember *worker = method;
    worker->static_member = !frame.receiver;
    worker->closure_member = frame.kind == FIR_AS3_CLOSURE;
    FirTaskCaptures captures = {0};
    captures.bound = frame.receiver;
    const int callable_body = frame.kind != FIR_AS3_TASK_BLOCK;
    const unsigned slot = callable_body ? worker->parameters + (worker->rest_parameter != 0) + 1U : 1U;
    const int snapshot = source_task_body_end(worker->type.kind, slot, callable_body ? &captures : NULL, at);
    if (frame.kind == FIR_AS3_TASK_FUNCTION && !source_failed())
    {
        mark_asinc_method(frame.at, &captures);
    }
    method = frame.parent ? &document->members[frame.parent - 1U] : NULL;
    member_mark = frame.owner_at;
    if (source_failed())
    {
        return 0;
    }
    if (callable_body)
    {
        char launcher[FIR_TEXT];
        strcpy(launcher, worker->name);
        const int closure = task_factory(launcher, (size_t)(worker - document->members), snapshot, frame.receiver, frame.at);
        if (frame.self >= 0)
        {
            source_closure_publish(frame.self, closure);
        }
        return closure;
    }
    const int callable = frame.receiver ? source_abc_bound(worker->name) :
        source_abc_static_read(source_abc_class_value(source_project_exported_name()), worker->name);
    return source_abc_launch(callable, &snapshot, 1, statement, frame.at);
}

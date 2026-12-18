/* Copyright (c) 2026 bhgv
 * EN: Lower an independent task body with lexical copies of used owner bindings.
 * RU: Понижать отдельное тело задачи с лексическими копиями использованных привязок.
 */

/* EN: Park exact method-local data and owned parser streams across the nested body.
 * RU: Сохранить состояние метода и его черновые потоки на время разбора тела задачи. */
typedef struct
{
#define BODY_STATE(field) unsigned char field[sizeof(field)];
#include "lower_task_state.inc"
#undef BODY_STATE
} SourceTaskBody;


/* EN: Track a syntactic task in the stack of staged bodies. The class owns its final FIR stream.
 * RU: Хранить задачу в стеке разбираемых тел. Готовым потоком FIR владеет объявление класса. */
typedef struct SourceTask
{
    struct SourceTask *outer;      /* Previously active task, borrowed until restore. / Предыдущая задача. */
    SourceTaskBody parent;          /* Parked owner method. / Сохранённое состояние владельца. */
    FILE *body;                    /* Borrowed final method FIR. / Заимствованный поток FIR метода. */
    FILE *prologue;                /* Staged capture initializers. / Подготовленные инициализаторы захвата. */
    FILE *statements;              /* Owned separately staged statement stream. / Собственные инструкции тела. */
    long offsets[FIR_TASK_CAPTURE_LIMIT + 1U]; /* Capture boundaries in the prologue. / Границы записей захвата. */
    int captured[FIR_TASK_CAPTURE_LIMIT]; /* Candidate index in the owner method. / Индекс кандидата у владельца. */
    unsigned char used[FIR_TASK_CAPTURE_LIMIT]; /* Whether the worker reads or writes it. / Использование. */
    unsigned count;                /* Initialized prefix of capture candidates. / Число кандидатов. */
    int parameter;                 /* Capture array SSA used by the child. / SSA массива у дочернего тела. */
    int live_cells;                /* Import mutable cells directly into this closure. */
    int self;                      /* Owner-side binding of the closure name, or -1. */
} SourceTask;

static SourceTask *task_body; /* Owned innermost active task in the serial parser. / Внутренняя активная задача. */


/* EN: Borrow the exact spelling of a name parked in task's owner.
 * RU: Заимствовать точное имя из сохранённого состояния владельца task. */
static const char *task_owner_name(const SourceTask *task, int name)
{
    return (const char *)task->parent.names + (size_t)name * sizeof(names[0]);
}


/* EN: Test whether name still identifies an installed capture in the child.
 * RU: Проверить, обозначает ли name захват в текущем теле задачи. */
static int source_task_capture_name(int name)
{
    return task_body && name >= 0 && (unsigned)name < task_body->count;
}


/* EN: Record use of the current name if it still denotes a captured binding.
 * RU: Отметить употребление имени, если оно всё ещё обозначает захваченную привязку. */
static void source_task_access(int name)
{
    if (!failed && source_task_capture_name(name))
    {
        task_body->used[name] = 1;
    }
}


/* EN: Restore the parked source state and retire just the task's private stream.
 * RU: Восстановить состояние владельца и закрыть собственный поток задачи. */
static void restore_task_owner(SourceTask *task)
{
#define BODY_STATE(field) memcpy(&field, task->parent.field, sizeof(field));
#include "lower_task_state.inc"
#undef BODY_STATE
    task_body = task->outer;
    if (task->prologue)
    {
        fclose(task->prologue);
    }
    fclose(task->statements);
    fir_source_body_marks(destination);
}


/* EN: Unwind a task left open by parser recovery, including both bodies' scratch streams.
 * RU: Закрыть незавершённое при восстановлении парсера тело и черновые потоки владельца. */
static void source_task_release(void)
{
    while (task_body)
    {
        SourceTask *task = task_body;
        restore_task_owner(task);
        free(task);
        release_body_streams();
    }
}


/* EN: Stage the child entry bindings from the incoming snapshot parameter.
 * RU: Подготовить начальные привязки из входного параметра со снимком. */
static void install_task_captures(SourceTask *task)
{
    task->parameter = table_value(T_ANY);
    destination = task->prologue;
    for (unsigned i = 0; i < task->count && !failed; ++i)
    {
        const int parent = task->captured[i];
        const int name = name_count++;
        strcpy(names[name], task_owner_name(task, parent));
        bindings[name] = -1;
        binding_scope[name] = 0;
        active[name] = 1;
        FirAbcType type;
        int constant;
        memcpy(&type, task->parent.abc_local_types + parent * sizeof(type), sizeof(type));
        memcpy(&constant, task->parent.immutable + parent * sizeof(constant), sizeof(constant));
        if (type.kind == T_VOID)
        {
            type.kind = T_ANY;
        }
        const int index = table_value(T_F64);
        const int value = table_value(T_ANY);
        if (!failed)
        {
            fprintf(destination, "    %%v%d: f64 = const.f64 %u\n"
                                 "    %%v%d: any = as.member_get %%v%d, %%v%d\n",
                index, i, value, task->parameter, index);
        }
        if (task->live_cells && !constant)
        {
            bindings[name] = value;
            table_bindings[name] = T_ANY;
            abc_local_types[name] = type;
            immutable[name] = parent == task->self;
            table_cells[name] = table_operation(T_AS_SLOT, "abc.capture_ref", value, -1);
            source_abc_debug_cell(name);
        }
        else
        {
            source_abc_bind_box(name, value, constant, &type, 0);
        }
        task->offsets[i + 1U] = ftell(destination);
        if (task->offsets[i + 1U] < 0)
        {
            reject("cannot stage AS3 task capture initializer");
        }
    }
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_task_body_begin(FILE *body, SourceMark at, int live_cells, int self)
{
    if (failed || for_step_context >= 0)
    {
        source_restore(at);
        reject(live_cells ? "closures require an enclosing AS3 method outside a for step" :
               "asinc bodies require an enclosing AS3 method outside a for step");
        return 0;
    }
    SourceTask *task = calloc(1, sizeof(*task));
    if (!task)
    {
        source_restore(at);
        reject("cannot stage AS3 task body");
        return 0;
    }
    task->statements = fir_temporary();
    task->prologue = fir_temporary();
    if (!task->statements || !task->prologue)
    {
        if (task->statements)
        {
            fclose(task->statements);
        }
        if (task->prologue)
        {
            fclose(task->prologue);
        }
        free(task);
        source_restore(at);
        reject("cannot stage AS3 task body");
        return 0;
    }
    task->body = body;
    task->outer = task_body;
    task->live_cells = live_cells;
    task->self = self;
    for (int i = 0; i < name_count; ++i)
    {
        if (active[i] && bindings[i] >= 0)
        {
            task->captured[task->count++] = i;
        }
    }
#define BODY_STATE(field) memcpy(task->parent.field, &field, sizeof(field));
#include "lower_task_state.inc"
#undef BODY_STATE
    configure_body(body, FIR_AS3);
    source_restore(at);
    task_body = task;
    fputs("FIR 1.0\nmodule @project\nsource_language as3\nsource_semantics abc_project\n"
          "func @main() -> void {\n^entry:\n", body);
    install_task_captures(task);
    destination = task->statements;
    fir_source_body_marks(destination);
    return 1;
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_closure_self(int name)
{
    const int self = local_shadow(name, 1);
    if (failed)
    {
        return -1;
    }
    const int placeholder = table_operation(T_ANY, "abc.nullish \"undefined\"", -1, -1);
    bindings[self] = placeholder;
    table_bindings[self] = T_ANY;
    abc_local_types[self] = (FirAbcType){T_ANY, ""};
    table_cells[self] = table_operation(T_AS_SLOT, "as.local", placeholder, -1);
    return failed ? -1 : self;
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
void source_closure_publish(int self, int value)
{
    if (!failed)
    {
        fprintf(destination, "    as.store %%v%d, %%v%d\n", table_cells[self], value);
    }
    active[self] = 0;
}


/* EN: Build the owner Array with only used values. A closure retains mutable cells.
 * RU: Создать массив владельца из используемых значений. Замыкание хранит изменяемые ячейки. */
static int task_snapshot(const SourceTask *task, FirTaskCaptures *captures, unsigned count)
{
    int list = -1;
    int missing = -1;
    for (unsigned i = 0; i < count; ++i)
    {
        int value;
        if (task->used[i])
        {
            const int name = task->captured[i];
            const int cell = captures && !immutable[name];
            value = cell ? local_ref(name, location, 1) : source_read(name);
            if (captures)
            {
                captures->slots[i] = cell ? FIR_TASK_CAPTURE_REF : FIR_TASK_CAPTURE_VALUE;
            }
        }
        else
        {
            if (missing < 0)
            {
                missing = table_operation(T_ANY, "abc.nullish \"undefined\"", -1, -1);
            }
            value = missing;
        }
        list = source_abc_literal_item(list, value);
    }
    return source_abc_literal_value(list, -1, 1);
}


/* EN: Append the selected FIR range from an owned staging stream to the final body.
 * RU: Дописать выбранный диапазон FIR из чернового потока в готовое тело. */
static void copy_task_range(FILE *from, FILE *to, long start, long end)
{
    if (start < 0 || end < start || fseek(from, start, SEEK_SET))
    {
        reject("cannot seek AS3 task body");
        return;
    }
    char buffer[4096];
    for (long remaining = end - start; remaining > 0;)
    {
        const size_t count = remaining < (long)sizeof(buffer) ? (size_t)remaining : sizeof(buffer);
        if (fread(buffer, 1, count, from) != count || fwrite(buffer, 1, count, to) != count)
        {
            reject("cannot copy AS3 task body");
            return;
        }
        remaining -= (long)count;
    }
}


/* EN/RU: See source_asinc.h. / См. source_asinc.h. */
int source_task_body_end(FirType result, unsigned param, FirTaskCaptures *captures, SourceMark at)
{
    SourceTask *task = task_body;
    unsigned count = task->count;
    while (count && !task->used[count - 1U])
    {
        --count;
    }
    if (captures)
    {
        captures->count = count;
    }
    source_restore(at);
    if (!failed && result == T_ANY && !path_closed)
    {
        source_abc_return(-1);
    }
    else if (!failed && result != T_VOID && !path_closed)
    {
        reject(task->live_cells ? "closure may finish without returning its declared value" :
               "task function may finish without returning its declared value");
    }
    if (!failed)
    {
        terminal = path_closed;
        source_finish();
        if (fflush(task->prologue) || ferror(task->prologue))
        {
            reject("cannot finalize AS3 task capture initializers");
        }
        if (count && !failed)
        {
            if (task->live_cells)
            {
                fprintf(task->body, "    %%v%d: any = abc.task_captures\n", task->parameter);
            }
            else
            {
                fprintf(task->body, "    %%v%d: any = abc.param %u\n", task->parameter, param);
            }
        }
        for (unsigned i = 0; i < count && !failed; ++i)
        {
            if (task->used[i])
            {
                copy_task_range(task->prologue, task->body, task->offsets[i], task->offsets[i + 1U]);
            }
        }
        if (!failed)
        {
            copy_task_range(task->statements, task->body, 0, ftell(task->statements));
        }
        if (ferror(task->statements) || fflush(task->body) || ferror(task->body))
        {
            reject("cannot finalize AS3 task body");
        }
    }
    const int rejected = failed;
    release_body_streams();
    restore_task_owner(task);
    failed |= rejected;
    const int snapshot = failed ? -1 : task_snapshot(task, captures, count);
    free(task);
    return snapshot;
}

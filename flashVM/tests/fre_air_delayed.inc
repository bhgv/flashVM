/* Copyright (c) 2027 bhgv
 * EN: Verify the AIR 50 delayed-load gate with trusted, counted initializers.
 * RU: Проверить отложенный запуск AIR 50 по счётчикам доверенных обработчиков.
 */
unsigned int opened; /* Initializer entries / Входы в инициализатор. */
unsigned int closed; /* Finalizer entries / Входы в финализатор. */


/* EN: Supply a working context factory and identify the extension state.
 * RU: Выдать рабочую фабрику и отметить данные расширения. */
void activate(void **data, FREContextInitializer *init, FREContextFinalizer *end)
{
    ++opened;
    open_extension(data, init, end);
    *data = &opened;
}


/* EN: Leave an incomplete table after allocating extension data.
 * RU: Вернуть неполную таблицу после создания данных расширения. */
void reject(void **data, FREContextInitializer *, FREContextFinalizer *)
{
    ++opened;
    *data = &opened;
}


/* EN: Count only recognized extension data and reject duplicate cleanup in tests.
 * RU: Считать только известные данные и проверять отсутствие повторной очистки. */
void release_data(void *data)
{
    if (data == &opened)
    {
        ++closed;
    }
}


/* [GC:] EN: Verify owner publication, no early callback, null folder only,
 * one-shot activation, failed activation cleanup and cancellation before load.
 * RU: Проверить публикацию у владельца без раннего запуска, каталог null,
 * однократность, очистку при ошибке и отмену до загрузки. */
bool delayed(FVM_Context *owner, FVM_Object *root, unsigned char version)
{
    FVM_FREExtension *ext = 0;
    FVM_FREExtension *unused = 0;
    FVM_FREContext *manual = 0;
    opened = 0;
    closed = 0;
    CHECK(fvm_fre_extension_defer(owner, "late", 1, activate, release_data, &ext) == FVM_OK);
    CHECK(fvm_fre_extension_defer(owner, "late", 1, activate, release_data, &unused) == FVM_INVALID_ARGUMENT);
    CHECK(!unused && !opened && !closed);
    CHECK(fvm_fre_context_create(ext, 0, &manual) == FVM_NOT_FOUND && !manual);
    FVM_Value args[2], result;
    CHECK(fvm_value_string(args, "late") == FVM_OK);
    fvm_value_undefined(args+1);
    args[1].type = FVM_VALUE_NULL;
    CHECK(run(root, Factory, args, result) == FVM_OK && result.type == FVM_VALUE_NULL);
    if (version == 44)
    {
        const FVM_Result denied = run(root, Activate, args, result);
        CHECK(denied == FVM_UNSUPPORTED);
        CHECK(fvm_fre_extension_close(ext) == FVM_OK && !opened && !closed);
        return true;
    }
    CHECK(fvm_value_string(args+1, "folder") == FVM_OK);
    CHECK(run(root, Activate, args, result) == FVM_EXCEPTION && !opened);
    CHECK(fvm_exception_clear(owner) == FVM_OK);
    fvm_value_undefined(args+1);
    args[1].type = FVM_VALUE_NULL;
    CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
    CHECK(run(root, Activate, args, result) == FVM_OK && result.type == FVM_VALUE_BOOLEAN && result.boolean);
    CHECK(run(root, Activate, args, result) == FVM_OK && result.boolean && opened == 1);
    CHECK(run(root, Factory, args, result) == FVM_OK && result.type == FVM_VALUE_OBJECT);
    CHECK(fvm_fre_extension_close(ext) == FVM_OK && closed == 1);
    CHECK(run(root, Activate, args, result) == FVM_OK && !result.boolean);
    CHECK(fvm_fre_extension_defer(owner, "late", 1, reject, release_data, &ext) == FVM_OK);
    CHECK(run(root, Activate, args, result) == FVM_OK && !result.boolean);
    CHECK(run(root, Activate, args, result) == FVM_OK && !result.boolean);
    CHECK(fvm_fre_extension_close(ext) == FVM_OK && opened == 2 && closed == 2);
    CHECK(fvm_fre_extension_defer(owner, "late", 1, activate, release_data, &unused) == FVM_OK);
    CHECK(fvm_fre_extension_close(unused) == FVM_OK && opened == 2 && closed == 2);
    return true;
}

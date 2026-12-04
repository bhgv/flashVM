/* Copyright (c) 2026 bhgv
 * EN: Verify that native superclass initialization keeps the loaded AS2 receiver.
 * RU: Проверить инициализацию объекта AS2 нативным конструктором предка.
 */


/* EN: Report the failed contract check and stop the test.
 * RU: Сообщить о нарушении проверяемого контракта и остановить тест. */
static void check_native_super(bool success, const char *description)
{
    if (!success)
    {
        fprintf(stderr, "%s: %s\n", __FILE__, description);
        exit(EXIT_FAILURE);
    }
}


/* [GC:] EN: Exercise super() and super.connect(null) in an isolated SWF 8 context owned
 * by runtime. Also exercise a borrowed super.connect through apply. mode selects interpretation
 * or native JIT and the fixture checks real entries.
 * RU: Выполнить super() и super.connect(null) в отдельном контексте SWF 8 runtime.
 * Дополнительно вызвать заимствованный super.connect через apply.
 * mode выбирает интерпретатор или нативный JIT с проверкой реальных входов. */
static void native_connection_super(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char swf[] = {'F', 'W', 'S', 8, 16, 0, 0, 0, 8, 0, 0, 12, 1, 0, 0, 0};
    FVM_Context *context = 0;
    check_native_super(fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_load_memory(context, swf, sizeof(swf)) == FVM_OK && fvm_standard_install(context) == FVM_OK,
        "load SWF 8 and install native NetConnection");

    Bytes constructor_body;
    integer(constructor_body, 0);
    variable(constructor_body, "super");
    text(constructor_body, "");
    constructor_body.push_back(FVM_AVM1_ACTION_CALL_METHOD);
    constructor_body.push_back(FVM_AVM1_ACTION_POP);
    constructor_body.push_back(FVM_AVM1_ACTION_END);
    const FVM_Value subclass = define(context, "RemoteConnection", 0, 0, constructor_body);
    extend(context, "RemoteConnection", "NetConnection");

    const unsigned char push_null[] = {FVM_AVM1_ACTION_PUSH, 1, 0, FVM_AVM1_PUSH_NULL};
    Bytes connect_body;
    connect_body.assign(push_null, push_null + sizeof(push_null));
    integer(connect_body, 1);
    reg(connect_body, 1);
    text(connect_body, "connect");
    connect_body.push_back(FVM_AVM1_ACTION_CALL_METHOD);
    result(connect_body);
    const FVM_Value connect_method = define(context, "superConnect", 2, FVM_AVM1_F2_PRELOAD_SUPER, connect_body);

    Bytes apply_body;
    apply_body.assign(push_null, push_null + sizeof(push_null));
    integer(apply_body, 1);
    apply_body.push_back(FVM_AVM1_ACTION_INIT_ARRAY);
    reg(apply_body, 1);
    integer(apply_body, 2);
    reg(apply_body, 1);
    text(apply_body, "connect");
    apply_body.push_back(FVM_AVM1_ACTION_GET_MEMBER);
    text(apply_body, "apply");
    apply_body.push_back(FVM_AVM1_ACTION_CALL_METHOD);
    result(apply_body);
    const FVM_Value apply_method = define(context, "borrowConnect", 2, FVM_AVM1_F2_PRELOAD_SUPER, apply_body);

    FVM_Object *subclass_prototype = prototype(context, subclass);
    check_native_super(fvm_object_set(context, subclass_prototype, "connect", &connect_method) == FVM_OK &&
        fvm_object_set(context, subclass_prototype, "borrowConnect", &apply_method) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK, "install the override and select execution mode");

    FVM_ExecutionStats before, after;
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    FVM_Object *instance = 0;
    FVM_Object *instance_prototype = 0;
    FVM_Value out;
    check_native_super(fvm_execution_get_stats(context, &before) == FVM_OK &&
        fvm_function_construct(context, subclass.object, 0, 0, &instance) == FVM_OK &&
        fvm_gc_pin(context, instance) == FVM_OK && fvm_execution_get_stats(context, &after) == FVM_OK &&
        (after.native_entries > before.native_entries) == (mode == FVM_EXECUTION_JIT),
        "execute super() in the selected backend");
    check_native_super(fvm_object_get_prototype(context, instance, &instance_prototype) == FVM_OK &&
        instance_prototype == subclass_prototype, "retain the subclass prototype");
    check_native_super(fvm_object_get(context, instance, "connected", &out) == FVM_OK &&
        out.type == FVM_VALUE_BOOLEAN && !out.boolean, "initialize native state on the original instance");
    check_native_super(fvm_execution_get_stats(context, &before) == FVM_OK &&
        fvm_object_call(context, instance, "connect", 0, 0, &out) == FVM_OK &&
        out.type == FVM_VALUE_BOOLEAN && out.boolean && fvm_execution_get_stats(context, &after) == FVM_OK &&
        (after.native_entries > before.native_entries) == (mode == FVM_EXECUTION_JIT),
        "execute super.connect(null) on the initialized receiver in the selected backend");
    check_native_super(fvm_object_get(context, instance, "connected", &out) == FVM_OK &&
        out.type == FVM_VALUE_BOOLEAN && out.boolean, "observe connected state through the original receiver");
    check_native_super(fvm_object_call(context, instance, "close", 0, 0, &out) == FVM_OK &&
        fvm_object_get(context, instance, "connected", &out) == FVM_OK &&
        out.type == FVM_VALUE_BOOLEAN && !out.boolean, "close the original receiver normally");
    check_native_super(fvm_execution_get_stats(context, &before) == FVM_OK &&
        fvm_object_call(context, instance, "borrowConnect", 0, 0, &out) == FVM_OK &&
        out.type == FVM_VALUE_BOOLEAN && out.boolean && fvm_execution_get_stats(context, &after) == FVM_OK &&
        (after.native_entries > before.native_entries) == (mode == FVM_EXECUTION_JIT),
        "execute super.connect.apply(super, [null]) in the selected backend");
    check_native_super(fvm_object_get(context, instance, "connected", &out) == FVM_OK &&
        out.type == FVM_VALUE_BOOLEAN && out.boolean, "apply reaches the original receiver");
    check_native_super(fvm_gc_unpin(context, instance) == FVM_OK, "release the application root");
    fvm_context_destroy(context);
}

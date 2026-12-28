/* Copyright (c) 2026 bhgv
 * EN: Adapt the two Fircompiler call frames to the common result publisher.
 * RU: Передать кадры обоих вызовов Fircompiler общему издателю результатов.
 */


/* [GC:] EN: Compile a single rooted source with its ordinary namespace lookup.
 * RU: Собрать один удерживаемый исходник со штатным поиском в пространстве имён. */
void Fircompiler_compile(void *frame)
{
    F_Fircompiler_compile call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Fircompiler_compile, ret), sizeof(CompilerResult));
    build_source(&call, H, 0, NULL);
}


/* [GC:] EN: Compile a named module with multiple rooted editor snapshots.
 * RU: Собрать именованный модуль с несколькими удерживаемыми буферами редактора. */
void Fircompiler_compileworkspace(void *frame)
{
    F_Fircompiler_compileworkspace input;
    dvm_sys_capture(frame, &input, sizeof(input), offsetof(F_Fircompiler_compileworkspace, ret), sizeof(CompilerResult));
    F_Fircompiler_compile call = {0};
    call.ret = (void *)input.ret;
    call.source = input.source;
    call.path = input.path;
    call.optimize = input.optimize;
    call.language = 4;
    call.target = 1;
    build_source(&call, input.files, 0, NULL);
}


/* EN: Map debug policy independently of SWF container and version.
 * RU: Преобразовать политику отладки независимо от контейнера и версии. */
static WORD project_target(WORD debug)
{
    return debug == 0 ? DVM_COMPILER_TARGET_SWF9 :
        debug == 1 ? DVM_COMPILER_TARGET_DEBUG_SWF :
        debug == DVM_AS3_DEBUG_SCENE ? DVM_COMPILER_TARGET_DEBUG_SCENE :
        debug == DVM_AS3_LIST_SOURCES ? DVM_COMPILER_TARGET_PROJECT_SOURCES : 0;
}


/* [GC:] EN: Compile an AS3 project from the editor's typed snapshot tuple.
 * RU: Собрать проект AS3 из типизированного кортежа редакторских снимков. */
void Fircompiler_compileproject(void *frame)
{
    F_Fircompiler_compileproject input;
    dvm_sys_capture(frame, &input, sizeof(input), offsetof(F_Fircompiler_compileproject, ret), sizeof(CompilerResult));
    F_Fircompiler_compile call = {0};
    call.ret = (void *)input.ret;
    call.source = input.source;
    call.path = input.path;
    call.optimize = input.optimize;
    call.language = 3;
    call.target = project_target(input.debug);
    build_source(&call, input.files, 1, NULL);
}


/* EN: Pure query of the linked compiler capability. Return packed scalar.
 * RU: Чистый запрос возможности связанного компилятора. Packed scalar. */
void Fircompiler_targetavailable(void *frame)
{
    F_Fircompiler_targetavailable input;
    dvm_sys_capture(frame, &input, sizeof(input), offsetof(F_Fircompiler_targetavailable, ret), sizeof(WORD));
    const As3Target target = {input.swfversion, input.encoding};
    WORD result = valid_as3_target(&target) &&
        dvm_as3_target_available((unsigned)target.version, (DvmAs3Encoding)target.encoding);
    dvm_sys_scalar_result(&result, input.ret, sizeof(result));
}


/* [GC:] EN: Compile copied project inputs with an exact SWF output contract.
 * RU: Собрать снимки проекта с точным договором вывода SWF. */
void Fircompiler_compileprojecttarget(void *frame)
{
    F_Fircompiler_compileprojecttarget input;
    dvm_sys_capture(frame, &input, sizeof(input), offsetof(F_Fircompiler_compileprojecttarget, ret), sizeof(CompilerResult));
    F_Fircompiler_compile call = {0};
    const As3Target target = {input.swfversion, input.encoding};
    call.ret = (void *)input.ret;
    call.source = input.source;
    call.path = input.path;
    call.optimize = input.optimize;
    call.language = 3;
    call.target = project_target(input.debug);
    build_source(&call, input.files, 1, &target);
}


/* [GC:] EN: Compile a named AVM1 program using the same snapshot ownership.
 * RU: Собрать именованный AVM1 с тем же владением снимками. */
void Fircompiler_compilelegacy(void *frame)
{
    F_Fircompiler_compilelegacy input;
    dvm_sys_capture(frame, &input, sizeof(input), offsetof(F_Fircompiler_compilelegacy, ret), sizeof(CompilerResult));
    F_Fircompiler_compile call = {0};
    call.ret = (void *)input.ret;
    call.source = input.source;
    call.path = input.path;
    call.optimize = input.optimize;
    call.language = input.language;
    call.target = input.target;
    build_source(&call, input.files, 2, NULL);
}

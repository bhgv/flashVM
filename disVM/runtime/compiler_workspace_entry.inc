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
    build_source(&call, H, 0);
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
    build_source(&call, input.files, 0);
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
    call.target = input.debug == 0 ? DVM_COMPILER_TARGET_SWF9 :
        input.debug == 1 ? DVM_COMPILER_TARGET_DEBUG_SWF :
        input.debug == DVM_AS3_DEBUG_SCENE ? DVM_COMPILER_TARGET_DEBUG_SCENE :
        input.debug == DVM_AS3_LIST_SOURCES ? DVM_COMPILER_TARGET_PROJECT_SOURCES : 0;
    build_source(&call, input.files, 1);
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
    build_source(&call, input.files, 2);
}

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
    build_source(&call, H);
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
    build_source(&call, input.files);
}

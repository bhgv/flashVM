# Copyright (c) 2026 bhgv
# EN: Compile a source file through Dis IDE's native debug entry and print its SWF as hex.
# RU: Собрать исходник штатным отладочным входом Dis IDE и вывести SWF в hex.
implement CompilerTest;
include "sys.m";
include "draw.m";
include "fircompiler.m";

CompilerTest: module
{
    init: fn(nil: ref Draw->Context, argv: list of string);
};

init(nil: ref Draw->Context, argv: list of string)
{
    sys := load Sys Sys->PATH;
    compiler := load Fircompiler Fircompiler->PATH;
    if (compiler == nil)
        raise "fail: compiler unavailable";
    path := "control.as";
    fd := sys->open(path, Sys->OREAD);
    if (fd == nil)
        raise "fail: cannot open AS3 source";
    buffer := array[65537] of byte;
    size := sys->readn(fd, buffer, len buffer);
    if (size <= 0 || size == len buffer)
        raise "fail: invalid AS3 source length";
    (status, swf, debug, message, nil, nil, nil, nil, nil, nil) :=
        compiler->compile(Fircompiler->AS3, Fircompiler->DebugSwf, 0, buffer[:size], path);
    if (status != Fircompiler->Ok || len swf < 8 || string swf[:3] != "CWS" ||
        int swf[3] != 9 || len debug != 0)
        raise "fail: " + message;
    for (i := 0; i < len swf; i++)
        sys->print("%2.2ux", int swf[i]);
    sys->print("\n");
}

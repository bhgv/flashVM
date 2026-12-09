# Copyright (c) 2026 bhgv
# EN: Check a native build and child launch with a logical source name only.
# RU: Проверить нативную сборку и запуск по логическому имени исходника.
implement DraftCheck;
include "sys.m";
include "fircompiler.m";
include "limboscript.m";

DraftCheck: module { init: fn(); };


# EN: Build a program held in the caller's buffer and start its independent entry.
# RU: Собрать программу из буфера вызывающей задачи и запустить её точку входа.
init()
{
    sys := load Sys Sys->PATH;
    compiler := load Fircompiler Fircompiler->PATH;
    runner := load Limboscript Limboscript->PATH;
    marker := "/NeverWritten.b";
    source := "implement Draft; include \"sys.m\"; Draft: module { init: fn(); };\n" +
        "init() { sys := load Sys Sys->PATH; sys->print(\"PASS unsaved Limbo buffer: %d\\n\", 42); }\n";
    (status, image, nil, diagnostic, nil, nil, nil, nil, nil, nil) :=
        compiler->compile(Fircompiler->Limbo, Fircompiler->Dis, 0, array of byte source, marker);
    if (status != Fircompiler->Ok) {
        raise "fail: " + diagnostic;
    }
    if (!runner->run(image) || sys->open(marker, Sys->OREAD) != nil) {
        raise "fail: unsaved launch";
    }
    sys->sleep(40);
}

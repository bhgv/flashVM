# Copyright (c) 2026 bhgv
# EN: Check a source interface beyond bit 31 of the project closure.
# RU: Проверить исходный интерфейс за 31-м битом замыкания проекта.

implement HighUnit;
include "sys.m";
include "fircompiler.m";
HighUnit: module {init: fn();};


# EN: Compile a wide project twice. The second version omits the required method.
# RU: Дважды собрать широкий проект. Во втором варианте отсутствует обязательный метод.
init()
{
    sys := load Sys Sys->PATH;
    compiler := load Fircompiler Fircompiler->PATH;
    inputs := array[34] of (string, array of byte);
    for (index := 0; index < 33; index++) {
        name := "Unused" + string index;
        inputs[index] = ("/project/bounds/" + name + ".as3",
            array of byte ("package bounds { public class " + name + " {} }"));
    }
    inputs[33] = ("/project/bounds/High.as3",
        array of byte "package bounds { public interface High { function reading():int; } }");
    prefix := "package { import bounds.High; public class Entry extends flash.display.Sprite implements High { ";
    suffix := "public function Entry() { super(); } } }";
    good := array of byte (prefix + "public function reading():int { return 64; } " + suffix);
    bad := array of byte (prefix + suffix);
    (status, movie, nil, diagnostic, nil, nil, nil, nil, nil, detail) :=
        compiler->compileproject(1, 0, good, "/project/Entry.as3", inputs);
    if (status != Fircompiler->Ok || len movie == 0) {
        raise "valid interface " + diagnostic + detail;
    }
    (status, movie, nil, diagnostic, nil, nil, nil, nil, nil, detail) =
        compiler->compileproject(1, 0, bad, "/project/Entry.as3", inputs);
    if (status != Fircompiler->Source || len movie != 0 ||
        detail != "incompatible AS3 interface method reading: bounds.High") {
        raise "unexpected high-index method diagnostic " + diagnostic + detail;
    }
    sys->print("PASS AS3 interface at source index 34: implementation accepted and missing method refused\n");
}

# Copyright (c) 2026 bhgv
# EN: Check exact nested instance selection in the vector owner.
# RU: Проверить точное выделение вложенного экземпляра у владельца графики.
implement SourceNavigation;
include "sys.m";
include "idevector.m";
include "fircompiler.m";

SourceNavigation: module {
    init: fn();
};


# EN: Open the right instance of one shared nested symbol and restore that exposure.
# RU: Открыть правый экземпляр общего вложенного символа и восстановить этот кадр.
init()
{
    sys := load Sys Sys->PATH;
    vector := load Idevector Idevector->PATH;
    source := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\nM|1|3\n" +
        "G|1|Badge|1\nA|0|14697540|0|1|~|M 0 0 L 40 0 L 40 40 L 0 40 Z\n" +
        "C|1|1|Badge|40|40|~\nT|2|Holder|2|Holder|80|60\nL|BadgeLayer|1\nK|1\n" +
        "P|badge|1|0|0|1|~|M 0 0 L 40 0 L 40 40 L 0 40 Z\nE|2\n" +
        "L|Actor|1\nK|1\nK|2\n" +
        "P|left|2|0|0|1|~|M 100 100 L 180 100 L 180 160 L 100 160 Z\n" +
        "P|right|2|0|0|1|~|M 240 100 L 320 100 L 320 160 L 240 160 Z\n" +
        "</metadata>\n</svg>";
    (status, doc) := vector->parse(source);
    if (status != vector->Ok) {
        raise "fail: nested source navigation fixture";
    }
    (nil, nil, slot, route) := vector->openclipplacement(doc, 2, 255, 115, 1, 1);
    if (slot != 1 || route == "") {
        raise "fail: the source belongs to the nested Badge instance";
    }
    (nil, nil, doc.shapes) = vector->mixedexposure(doc, 1);
    revision := doc.revision;
    (extent, nil, layer) := vector->showboundplacement(doc, 2, 1, route);
    selected := doc.selection;
    if (extent != 3 || layer != 1 || len doc.shapes != 2 || selected == nil ||
        selected.chosen[0] || selected.chosen[1] != 1 || selected.source != doc.shapes ||
        doc.revision != revision || doc.project != source) {
        raise "fail: tab navigation selected the wrong copy or modified the SVG";
    }
    sys->print("PASS source navigation selected only the right nested instance\n");
    projectpaths(sys);
}

# EN: Require only the actual imported source in a normal AS3 build's small path list.
# RU: Сверить краткий список исходников обычной сборки AS3 с фактическим импортом.
projectpaths(sys: Sys)
{
    native := load Fircompiler Fircompiler->PATH;
    entry := "package { import flash.display.Sprite; import tools.scale; " +
        "public class Entry extends Sprite { public function Entry() { super(); trace(scale(21)); } } }";
    files := array[] of {
        ("/tools/scale.as3", array of byte "package tools { public function scale(x:Number):Number { return x * 2; } }"),
        ("/unused.as3", array of byte "package { public function unused():Number { return 0; } }")};
    (status, movie, paths, note, nil, nil, nil, nil, file, nil) :=
        native->compileproject(1, Fircompiler->ListSources, array of byte entry, "/Entry.as3", files);
    expected := "PATHS1\n2f456e7472792e617333\n2f746f6f6c732f7363616c652e617333\n";
    if (status != Fircompiler->Ok || movie == nil || string paths != expected) {
        sys->print("%s %s\n", file, note);
        raise "fail: normal SWF build reported an incorrect source set";
    }
    sys->print("PASS compiled SWF selected only its entry and imported source\n");
}

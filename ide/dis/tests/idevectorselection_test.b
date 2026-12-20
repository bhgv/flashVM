# Copyright (c) 2026 bhgv
# EN: Exercise separate fill, stroke and marquee editing in the real SVG model.
# RU: Проверить отдельную правку заливки, обводки и частей в рабочей модели SVG.
implement IdevectorselectionTest;
include "sys.m";
include "idevector.m";

sys: Sys; # EN/RU: Test output / вывод проверки.
v: Idevector; # EN/RU: Production model / рабочая модель.


# EN: Run each public model scenario.
# RU: Выполнить каждый сценарий через публичные операции модели.
IdevectorselectionTest: module
{
    init: fn();
};


# EN: Terminate with the first failed behavior.
# RU: Завершить с первым нарушенным поведением.
require(ok: int, reason: string)
{
    if (!ok) {
        sys->print("FAIL selection: %s\n", reason);
        raise "fail: selection";
    }
}


# EN: Read plain SVG into a private arrow-tool document.
# RU: Открыть SVG в отдельном документе со стрелкой выделения.
page(body: string): ref Idevector->Document
{
    (status, doc) := v->parse("<svg width=\"1000\" height=\"600\">"+body+"</svg>");
    require(status == v->Ok, "open sample");
    doc.tool = v->Select;
    return doc;
}


# EN: Deliver a checked gesture with logical press and release positions.
# RU: Передать жест с логическими координатами нажатия и отпускания.
arrow(doc: ref Idevector->Document, x, y, a, b, whole: int)
{
    require(v->selectgesture(doc, Idevector->Point(x,y), Idevector->Point(a,b), whole) == v->Ok,
        "accept arrow gesture");
}


# EN: Verify that copying the selection returns a valid private SVG document.
# RU: Убедиться, что копирование выделения возвращает допустимый SVG.
copied(doc: ref Idevector->Document): ref Idevector->Document
{
    (status, result) := v->parse(v->copy(doc));
    require(status == v->Ok, "selection SVG copy parses");
    return result;
}


# EN: Preserve the original stroke and curves when only its fill is moved or deleted.
# RU: Сохранить исходный штрих и кривые при перемещении и удалении заливки.
components()
{
    doc := page("<rect id=\"box\" x=\"100\" y=\"100\" width=\"200\" height=\"140\" fill=\"#e18437\" stroke=\"#245ac4\" stroke-width=\"6\"/>");
    original := doc.shapes;
    arrow(doc, 200, 150, 200, 150, 0);
    part := copied(doc).shapes[0];
    require(doc.shapes == original && !doc.nundo && part.fill && !part.width, "fill click is transient");
    arrow(doc, 200, 150, 430, 150, 0);
    require(len doc.shapes == 2 && doc.shapes[0].nodes[0].x == 330 &&
        doc.shapes[1].nodes[0].x == 100 && doc.shapes[1].objectid == "box" &&
        doc.shapes[1].color == 16r245ac4 && !doc.shapes[1].fill, "move only the fill");
    require(v->history(doc, 0) && doc.shapes == original, "undo recovers exact combined shape");
    arrow(doc, 200, 100, 200, 100, 0);
    piece := copied(doc).shapes[0];
    require(!piece.fill && piece.width == 6 && len piece.nodes == 2, "one stroke segment");
    arrow(doc, 200, 100, 200, 60, 0);
    require(len doc.shapes == 3 && doc.shapes[2].nodes[0].y == 60 &&
        doc.shapes[0].nodes[0].y == 100, "move only the selected edge");
    require(v->history(doc, 0) && doc.shapes == original, "undo restores complete stroke");
    arrow(doc, 200, 100, 200, 100, 1);
    require(len copied(doc).shapes[0].nodes == 5 && !copied(doc).shapes[0].fill, "double click selects connected stroke");
    require(v->remove(doc) == v->Ok && len doc.shapes == 1 && doc.shapes[0].fill &&
        !doc.shapes[0].width, "delete stroke retains fill");
    require(v->history(doc, 0), "undo delete");
    arrow(doc, 200, 150, 200, 150, 0);
    require(v->paintcolor(doc, 0, 16r229955) == v->Ok && len doc.shapes == 2 &&
        doc.shapes[0].color == 16r229955 && doc.shapes[1].color == 16r245ac4, "fill swatch preserves outline color");
    require(v->history(doc, 0) && doc.shapes == original, "undo component recolor");
    arrow(doc, 200, 150, 200, 150, 1);
    arrow(doc, 200, 150, 240, 150, 0);
    require(len doc.shapes == 1 && doc.shapes[0].width == 6 && doc.shapes[0].fill &&
        doc.shapes[0].nodes[0].x == 140, "double fill click moves whole shape");
}


# EN: Verify partial fill and curved stroke clipping without rewriting a selected document.
# RU: Проверить отсечение заливки и кривого штриха без правки при выделении.
marquee()
{
    doc := page("<rect x=\"100\" y=\"100\" width=\"220\" height=\"170\" fill=\"#e18437\"/>"+
        "<path fill=\"none\" stroke=\"#245ac4\" stroke-width=\"6\" d=\"M 100 310 C 145 280 235 380 320 310\"/>");
    baseline := v->svg(doc);
    arrow(doc, 60, 130, 230, 365, 0);
    require(v->svg(doc) == baseline && !doc.nundo, "box leaves source untouched");
    picked := copied(doc);
    require(len picked.shapes == 2 && picked.shapes[0].fill && !picked.shapes[1].fill &&
        picked.shapes[1].nodes[1].verb == v->Cubic && picked.shapes[1].nodes[1].x == 230,
        "box copies only contained fill and cubic interval");
    arrow(doc, 160, 180, 480, 180, 0);
    require(len doc.shapes == 4 && doc.nundo == 1 &&
        doc.shapes[1].nodes[0].x >= 420 && doc.shapes[3].nodes[1].x == 550, "box moves both clipped pieces");
    written := v->svg(doc);
    (status, opened) := v->parse(written);
    require(status == v->Ok && v->svg(opened) == written, "clipped geometry reopens exactly");
    require(v->history(doc, 0) && v->svg(doc) == baseline, "one undo restores both paths");
}


# EN: Apply revision-local dock commands to a selected fill, preserving the original on duplication.
# RU: Применить команды полки к выделенной заливке, сохранив оригинал при дублировании.
transforms()
{
    doc := page("<rect id=\"box\" x=\"140\" y=\"100\" width=\"530\" height=\"320\" fill=\"#e18437\"/>");
    baseline := v->svg(doc);
    arrow(doc, 200, 150, 200, 150, 1);
    require(v->transformselection(doc, 0, 26000, 16000, 0) == v->Ok &&
        doc.shapes[0].nodes[0].x == 260 && doc.shapes[0].nodes[0].y == 160 &&
        doc.shapes[0].objectid == "box", "absolute move anchors upper left");
    require(v->transformselection(doc, 13, 12000, 5000, 1) == v->Ok &&
        len doc.shapes == 2 && doc.shapes[0].nodes[0].x == 260 &&
        doc.shapes[1].nodes[0].x == 380 && doc.shapes[1].nodes[0].y == 210 &&
        doc.shapes[1].objectid == "", "relative duplicate preserves original and avoids repeated SVG IDs");
    require(v->transformselection(doc, 26, 30000, 16000, 0) == v->Ok &&
        doc.shapes[1].nodes[0].x == 610 && doc.shapes[1].nodes[0].y == 370,
        "absolute dimensions anchor bottom right");
    require(v->transformselection(doc, 27, 5000, 5000, 0) == v->Ok &&
        doc.shapes[1].nodes[0].x == 610 && doc.shapes[1].nodes[0].y == 370 &&
        doc.shapes[1].nodes[1].x == 760, "relative scale preserves top left");
    require(v->transformselection(doc, 45, 9000, 0, 0) == v->Ok &&
        doc.shapes[1].nodes[1].x == 610 && doc.shapes[1].nodes[1].y == 520,
        "relative rotation uses the chosen anchor");
    require(v->transformselection(doc, 36, 0, 0, 0) == v->Ok &&
        doc.shapes[1].nodes[1].x == 680 && doc.shapes[1].nodes[1].y == 290,
        "absolute angle restores a horizontal first edge");
    history := doc.nundo;
    require(v->transformselection(doc, 9, 1000000, 0, 0) == v->Limit && doc.nundo == history,
        "out-of-bounds transform has no history effect");
    while (history-- > 0) {
        require(v->history(doc, 0), "undo entire transform");
    }
    require(v->svg(doc) == baseline, "Undo preserves the exact original vector document");
}


# EN: Test edit and clipboard semantics in the model used by the paired desktop.
# RU: Проверить правку и буфер обмена в модели парного рабочего стола.
init()
{
    sys = load Sys Sys->PATH;
    v = load Idevector Idevector->PATH;
    require(v != nil, "load model");
    components();
    sys->print("PASS selection fill and stroke independently with exact Undo\n");
    marquee();
    sys->print("PASS selection marquee partitions, copies, moves and reopens SVG curves\n");
    transforms();
    sys->print("PASS anchored absolute and relative transforms, duplicate and exact Undo\n");
}

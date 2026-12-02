# Copyright (c) 2026 bhgv
# EN: Check persisted SVG IDs on primitives, edited paths and clipboard copies.
# RU: Проверить ID SVG у простых фигур, правленых контуров и копий из буфера.


# EN: Use the real model and parser from the test owner. Require exact lookup,
# retention through edits/history and unique names after paste.
# RU: Использовать настоящую модель и разборщик из процесса теста.
# Проверить точный поиск, сохранение имени при правке и уникальность при вставке.
objectids()
{
    rectangle := "<rect id='hero.sprite' x='100' y='100' width='200' height='180' fill='#e04444'/>";
    line := "<line id='_Guide-1' x1='20' y1='400' x2='100' y2='400' fill='none' stroke='#000000'/>";
    (status, doc) := vector->parse("<svg>" + rectangle + line + "</svg>");
    require(status == vector->Ok && doc != nil, "named primitive import");
    original := vector->findshape(doc, "hero.sprite");
    require(original != nil && original.nodes[0].x == 100 &&
            vector->findshape(doc, "hero") == nil && vector->findshape(doc, "Hero.sprite") == nil,
            "exact case-sensitive lookup");
    canonical := vector->svg(doc);
    reopened: ref Idevector->Document;
    (status, reopened) = vector->parse(canonical);
    require(status == vector->Ok && vector->findshape(reopened, "_Guide-1") != nil &&
            vector->findshape(reopened, "hero.sprite") != nil && vector->svg(reopened) == canonical,
            "names persist across canonical SVG roundtrip");
    doc.tool = vector->Select;
    require(vector->pointer(doc, 1, 200, 190) == vector->Ok &&
            vector->pointer(doc, 3, 240, 220) == vector->Ok, "move named object");
    moved := vector->findshape(doc, "hero.sprite");
    require(moved != nil && moved.nodes[0].x == 140 && original.nodes[0].x == 100,
            "move retains ID on a new immutable shape");
    require(vector->history(doc, 0) && vector->findshape(doc, "hero.sprite") == original &&
            vector->history(doc, 1) && vector->findshape(doc, "hero.sprite") == moved,
            "undo and redo preserve object IDs");
    require(vector->pointer(doc, 1, 900, 500) == vector->Ok &&
            vector->pointer(doc, 3, 900, 500) == vector->Ok, "clear selection before appending the copy");
    require(vector->paste(doc, "<svg>" + rectangle + "</svg>") == vector->Ok &&
            len doc.shapes == 3 && doc.shapes[2].objectid == "" &&
            vector->findshape(doc, "hero.sprite") == moved, "paste clears the conflicting ID only on the copy");
    rejected: ref Idevector->Document;
    (status, rejected) = vector->parse("<svg>" + rectangle + rectangle + "</svg>");
    require(status == vector->Invalid && rejected == nil, "duplicate SVG IDs refused atomically");
    (status, rejected) = vector->parse("<svg><path id='1bad' d='M 0 0 L 10 10'/></svg>");
    require(status == vector->Invalid && rejected == nil, "invalid SVG ID refused atomically");
}

# Copyright (c) 2026 bhgv
# EN: Check non-destructive keyed layer masks after an SVG round trip.
# RU: Проверить недеструктивные маски по ключам после переоткрытия SVG.
implement Check;
include "sys.m";
include "idevector.m";

Check: module { init: fn(); };

Artwork: con "L|Artwork|1|0|Stencil\nK|1\n" +
    "P|instance|1|0|0|1|~|M 40 40 L 240 40 L 240 240 L 40 240 Z\n";
Detail: con "L|Detail|1|1|Stencil\nK|1\n" +
    "P|detail|0|255|0|1|~|M 40 140 L 240 140 L 240 210 L 40 210 Z\n";
Unrelated: con "L|Unrelated|1\nK|1\n" +
    "P|unrelated|0|65280|0|1|~|M 500 50 L 600 50 L 600 120 L 500 120 Z\n";
FirstMask: con "K|1\nP|mask|0|65535|1|1|~|M 100 20 L 180 20 L 180 260 L 100 260\n";
LaterMask: con "K|2\nP|mask|0|65535|0|1|~|M 160 20 L 220 20 L 220 260 L 160 260 Z\nK|3\n";
Symbol: con "T|1|Movie|1|movie_link|200|200\nL|Paint|1\nK|1\n" +
    "P|leaf|0|16711680|0|1|~|M 0 0 L 200 0 L 200 200 L 0 200 Z\nE|1\n";
MaskedSymbol: con "T|1|Movie|1|movie_link|200|200\nL|Paint|1|0|LocalMask\nK|1\n" +
    "P|leaf|0|16711680|0|1|~|M 0 0 L 200 0 L 200 200 L 0 200 Z\n" +
    "L|LocalMask|1\nK|1\nP|~|0|0|0|1|~|M 80 20 L 160 20 L 160 180 L 80 180 Z\nE|1\n";


# EN: Check visible geometry and paint without depending on the solver's start vertex.
# RU: Проверить видимую геометрию и оформление без зависимости от начальной вершины.
expect(path: ref Idevector->Shape, color, left, right: int)
{
    foundleft := 0;
    foundright := 0;
    for (i := 0; i < len path.nodes; i++) {
        node := path.nodes[i];
        if (node.verb == Idevector->Close) {
            continue;
        }
        if (node.x < left || node.x > right) {
            raise "fail: leaked artwork outside stencil";
        }
        foundleft |= node.x == left;
        foundright |= node.x == right;
    }
    if (!foundleft || !foundright || path.color != color || path.width || !path.fill) {
        raise "fail: masked bounds or paint";
    }
}


# EN: Keep an independent stencil inside a MovieClip when opening the library draft.
# RU: Сохранить отдельную маску внутри MovieClip при открытии черновика библиотеки.
checksymbol(vector: Idevector)
{
    draft := vector->create();
    draft.scene = "M|12|3\n" + MaskedSymbol + Artwork + "L|Stencil|1\n" + FirstMask + LaterMask;
    (extent, nil, art) := vector->mixedexposure(draft, 1);
    if (extent != 3 || len art != 1) {
        raise "fail: nested layer mask";
    }
    expect(art[0], 16711680, 120, 180);
    (nil, source, mode) := vector->librarydraft(draft, 1);
    (status, reopened) := vector->parse(source);
    if (!mode || status != vector->Ok || len reopened.shapes != 1) {
        raise "fail: library draft lost local mask";
    }
    expect(reopened.shapes[0], 16711680, 80, 160);
}


# EN: Compose, serialize, reopen, seek and pick without altering authored keys.
# RU: Собрать, сохранить, переоткрыть, перемотать и выбрать, не меняя исходные ключи.
init()
{
    sys := load Sys Sys->PATH;
    vector := load Idevector Idevector->PATH;
    if (vector == nil) {
        raise "fail: load idevector";
    }
    prefix := "M|12|3\n" + Symbol + Artwork + Detail + Unrelated;
    rows := prefix + "L|Stencil|1\n" + FirstMask + LaterMask;
    draft := vector->create();
    draft.scene = rows;
    (extent, nil, art) := vector->mixedexposure(draft, 1);
    if (extent != 3 || len art != 3) {
        raise "fail: stencil should never be foreground artwork";
    }
    expect(art[0], 16711680, 100, 180);
    expect(art[1], 255, 100, 180);
    expect(art[2], 65280, 500, 600);
    draft.shapes = art;
    saved := vector->scenewithcover(rows, vector->svg(draft));
    (status, reopened) := vector->parse(saved);
    if (status != vector->Ok || reopened.scene != rows || reopened.project != saved || len reopened.shapes != 3) {
        raise "fail: SVG lost mask metadata or first-frame cover";
    }
    expect(reopened.shapes[0], 16711680, 100, 180);
    (extent, nil, art) = vector->mixedexposure(reopened, 2);
    if (extent != 3 || len art != 3) {
        raise "fail: held target with moving stencil";
    }
    expect(art[0], 16711680, 160, 220);
    expect(art[1], 255, 160, 220);
    if (vector->pickmovieclip(reopened, 2, 170, 90) != 1 || vector->pickmovieclip(reopened, 2, 130, 90)) {
        raise "fail: selection coverage outside stencil";
    }
    (extent, nil, art) = vector->mixedexposure(reopened, 3);
    if (extent != 3 || len art != 1 || art[0].color != 65280) {
        raise "fail: blank stencil key";
    }
    reopened.scene = prefix + "L|Stencil|0\n" + FirstMask + LaterMask;
    (extent, nil, art) = vector->mixedexposure(reopened, 1);
    if (extent != 3 || len art != 1 || art[0].color != 65280) {
        raise "fail: hidden stencil";
    }
    if (vector->scenewithcover(prefix, vector->svg(draft)) != "" ||
        vector->scenewithcover(prefix + "L|Stencil|1|0|Artwork\n" + FirstMask, vector->svg(draft)) != "") {
        raise "fail: invalid layer relation";
    }
    (plan, problem) := vector->sceneplan(rows, 1);
    if (plan != "" || problem == "") {
        raise "fail: changing SWF artwork silently";
    }
    checksymbol(vector);
    sys->print("PASS keyed layer masks, pick coverage, SVG round trip and export guard\n");
}

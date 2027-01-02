# Copyright (c) 2026 bhgv
# EN: Read models and paged directory entries without an editor owner.
# RU: Читать модели и страницы каталога без владельца редактора.
implement ViewerFiles;
include "sys.m";
include "draw.m";
include "idefileops.m";


# EN: Read-only test entry. No GUI context or arguments required.
# RU: Точка входа теста чтения. Контекст GUI и аргументы не нужны.
ViewerFiles: module
{
    init: fn(nil: ref Draw->Context, nil: list of string);
};
include "desktop-file-edit.b";
include "desktop-viewer-files.b";


# EN: Remove the VFS identity header from a successful complete reply.
# RU: Отделить заголовок идентичности VFS от успешного полного ответа.
body(reply: string): string
{
    for (i := 0; i < len reply; i++) {
        if (reply[i] == '\n' && i > 0) {
            return reply[i+1:];
        }
    }
    return "!";
}


# EN: Check both page flags and complete snapshots in the injected test directory.
# RU: Сверить флаги страниц и полные снимки во временном каталоге теста.
init(nil: ref Draw->Context, nil: list of string)
{
    sys := load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    if (files == nil) {
        raise "fail: file module";
    }
    # EN: Match the native and Limbo paths across Unicode, classes and stars.
    # RU: Сверить нативный и Limbo разбор Unicode, классов и звёздочек.
    blocks := load Filebytes Filebytes->PATH;
    if (blocks == nil) {
        raise "fail: Filebytes matcher unavailable";
    }
    patterns := array[] of {"", "*", "?", "*a*b*", "*.o[!x]j", "*[0-9]?*c", "ЁЖИК.{obj,smd}", "[^a-z]", "x[", "*[f-a]", "船?.OBJ", "**a**b"};
    names := array[] of {"", "a", "abc", "ab3 c", "ёжик.OBJ", "Space name.OBJ", "x[", "船船.obj", "ALLAAB", "ё", "Z", "😀"};
    for (p := 0; p < len patterns; p++) {
        alternatives := viewermasks(patterns[p]);
        prepared := filemaskbytes(blocks, alternatives);
        for (m := 0; m < len names; m++) {
            if (viewermatchfast(blocks, prepared, alternatives, names[m]) != viewermatch(alternatives, names[m])) {
                raise "fail: native wildcard parity";
            }
        }
    }
    if (viewerdate(sys,1) != "1970-01-01 00:00" || viewerdate(sys,63072000) != "1972-01-01 00:00" ||
        viewerdate(sys,951782400) != "2000-02-29 00:00" || viewerdate(sys,2147483647) != "2038-01-19 03:14") {
        raise "fail: UTC cycle";
    }
    sys->print("PASS native wildcard parity and UTC boundaries\n");
    binary := viewerbinary(sys, files, "@BASE@/limit.glb");
    if (len binary != 1048577 || binary[:5] != "kAP+A" || binary[len binary-4:] != "AP+A" ||
        len viewerbinary(sys, files, "@BASE@/over.glb") != 1048581 ||
        viewerbinary(sys, files, "@BASE@/short.glb") != "kAP8=" ||
        viewerbinary(sys, files, "@BASE@/../short.glb") != "!" ||
        viewerbinary(sys, files, "@MODEL_DIR@") != "!") {
        raise "fail: binary snapshot limit or encoding";
    }
    sys->print("PASS binary VFS snapshot, across old byte threshold\n");
    # EN: Check the real VFS including failure before a large success prefix.
    # RU: Проверить реальный VFS, в том числе отказ до выдачи префикса успеха.
    (good, payload) := viewersnapshot(sys, files, "@MODEL_DIR@/large.txt");
    (bad, invalid) := viewersnapshot(sys, files, "@BASE@/bad-tail.smd");
    if (bad != "!" || len invalid || (blocks != nil &&
        (good != "k" || len payload != 4194307 || string payload[4194305:] != "Я"))) {
        raise "fail: large encoded VFS snapshot";
    }
    stl := viewerread(sys, files, "@BASE@/4096.StL");
    if (len stl != 6+4*((204884+2)/3) || stl[:10] != "k!STL!c29s" ||
        len viewerread(sys, files, "@BASE@/4097.StL") != 6+4*((204934+2)/3) ||
        viewerread(sys, files, "@BASE@/short.stl") != "!" ||
        viewerread(sys, files, "@BASE@/bad.stl") != "!" ||
        viewerread(sys, files, "@BASE@/marker.stl") != "!") {
        raise "fail: STL format detection";
    }
    sys->print("PASS binary STL solid header, 4096 and 4097 faces and bad text\n");
    for (order := 0; order < 9; order++) {
        query := "@" + string order + "\n@BASE@/ranked";
        if (order == 8) {
            query = "@0{ЁЖИК,entry [1]?}.{obj,smd}\n@BASE@/ranked";
        }
        offsets := array[] of {0, 30, 60, 90, 150};
        for (k := 0; k < len offsets; k++) {
            offset := offsets[k];
            got := viewerlist(sys, query, offset);
            expected := viewerread(sys, files, "@BASE@/expected/" + string order + "-" + string offset);
            if ("k" + got != expected) {
                sys->print("order=%d offset=%d\n%s\nexpected\n%s\n", order, offset, got, expected);
                raise "fail: ranked page";
            }
        }
        if ("k" + body(viewerlist(sys, "=" + query[1:], 0)) !=
            viewerread(sys, files, "@BASE@/expected/" + string order + "--1")) {
            raise "fail: complete ranked snapshot";
        }
    }
    # EN: Match the same files using compiled regex and glob code, then
    # exercise literal mode and failure on malformed expressions.
    # RU: Сверить файлы для regex и glob, проверить литералы и отказ при ошибке.
    regex := viewerlist(sys, "=0re:^(ЁЖИК|entry [1].)\\.(obj|smd)$\n@BASE@/ranked", 0);
    if ("k" + body(regex) != viewerread(sys, files, "@BASE@/expected/8--1") ||
        viewerlist(sys, "@0text:Ab[CD]*?.OBJ\n@BASE@/literal", 0) !=
            "1\nab[cd]*?.obj\tobj\t0\t2024-02-29 12:34\n" ||
        viewerlist(sys, "@0re:^(ab|a)*Z$\n@BASE@/literal", 0) != "0\n" ||
        viewerlist(sys, "@0re:(obj\n@BASE@/ranked", 0) != "!" ||
        viewerlist(sys, "@0re:a{2}\n@BASE@/ranked", 0) != "!") {
        raise "fail: compiled regex or literal pattern";
    }
    sys->print("PASS compiled glob, regex, literal pattern and invalid expressions\n");
    if (viewerlist(sys, "@8*\n@BASE@/ranked", 0) != "!" ||
        viewerlist(sys, "@0{a,b}{a,b}{a,b}{a,b}{a,b}{a,b}\n@BASE@/ranked", 0) != "!" ||
        viewerlist(sys, "@0*\n@BASE@/ranked", ViewerMaxOffset+1) != "!" ||
        viewerlist(sys, "@0*\n@BASE@/ranked", -1) != "!" ||
        viewerlist(sys, "@0*\n@BASE@/../ranked", 0) != "!" ||
        !viewermatch(viewermasks("*.o[!x]j"), "Space name.OBJ") ||
        viewermatch(viewermasks("*.o[!b]j"), "Space name.OBJ") ||
        !viewermatch(viewermasks("*[0-9]?*c"), "ab3 c")) {
        raise "fail: ranked arguments or masks";
    }
    if (!fileendpoint("ide-files-0") || !fileendpoint("ide-files-3") ||
        fileendpoint("ide-files-4") || fileendpoint("ide-files-0.obj") ||
        !fileendpoint("ide-analysis-8") || !fileendpoint("ide-debug-state") ||
        !fileendpoint("ide-compile-frame") || !fileendpoint("ide-link-scene") ||
        !fileendpoint("rpc/") || !fileendpoint("fonts/") || !fileendpoint("ide-assets/") ||
        !fileendpoint(".channels") || !fileendpoint(".execctl") || !fileendpoint(".varref") ||
        fileendpoint("fonts") || fileendpoint("rpc.obj") || !fileendpoint("ide-source") || fileendpoint("ide-analysis-8.as") || fileendpoint("ide-test.obj")) {
        raise "fail: reserved endpoints";
    }
    longest := "";
    for (length := 0; length < ViewerMaskLimit; length++) {
        longest += "?";
    }
    unmatched := viewerlist(sys, "@0re:^nomatch$\n@BASE@/ranked", 0);
    if (unmatched == "!" ||
        viewerlist(sys, "@0"+longest+"\n@BASE@/ranked", 0) != unmatched ||
        viewerlist(sys, "@0"+longest+"?\n@BASE@/ranked", 0) != "!" ||
        viewerlist(sys, "@0{a,b}{a,b}{a,b}{a,b}{a,b}\n@BASE@/ranked", 0) != unmatched) {
        raise "fail: compiled glob boundaries";
    }
    wide := ref ViewerItem("wide.obj", "obj", big 1 << 33, 1709210096, 0);
    narrow := ref ViewerItem("narrow.obj", "obj", big 31, 1709210096, 0);
    if (len viewermasks("{a,b}{a,b}{a,b}{a,b}{a,b}") != ViewerMaskChoices ||
        viewermasks(longest) == nil || viewermasks(longest+"?") != nil ||
        !viewerearlier(narrow, wide, 4) || !viewerearlier(wide, narrow, 5) ||
        viewerpage(sys, array[] of {wide}, 1, 0, 4, 1) != "1\nwide.obj\tobj\t8589934592\t2024-02-29 12:34\n") {
        raise "fail: wildcard limits or 64-bit size";
    }
    # EN/RU: Last page after switching to the heap / Последняя страница после перехода к куче.
    if (viewerlist(sys, "@1*.smd\n@BASE@/overflow", 256) != "257\npart000.SMD\tsmd\t0\t2024-02-29 12:34\n") {
        raise "fail: heap overflow fallback";
    }
    if ("k" + body(viewerlist(sys, "=1*.smd\n@BASE@/overflow", 0)) != viewerread(sys, files, "@BASE@/expected/overflow") ||
        viewerlist(sys, "=0*\n@BASE@/ranked", 1) != "!") {
        raise "fail: complete snapshot using heap or nonzero offset";
    }
    sys->print("PASS 45 sorted VFS pages and ten complete snapshots, byte counts, UTC, masks and query bounds\n");
    nested := viewerlist(sys, "@0**/sh?p.{obj,stl}\n@MODEL_DIR@", 0);
    if (nested != "2\nchild/deeper/ship.OBJ\tobj\t7\t2024-02-29 12:34\nchild/ship.obj\tobj\t7\t2024-02-29 12:34\n" ||
        viewerread(sys, files, "@MODEL_DIR@/child/deeper/ship.OBJ") != "kv 1 2 3") {
        sys->print("unexpected recursive page: %s\n", nested);
        raise "fail: recursive file query";
    }
    if (viewerlist(sys, "@0ch[iu]ld/deep*/sh?p.{obj,stl}\n@MODEL_DIR@", 0) !=
        "1\nchild/deeper/ship.OBJ\tobj\t7\t2024-02-29 12:34\n" ||
        viewerlist(sys, "@0**/ch*/ship.obj\n@MODEL_DIR@", 0) != nested ||
        viewerlist(sys, "@0ch*/../*.obj\n@MODEL_DIR@", 0) != "!" ||
        viewerlist(sys, "@0ch*//*.obj\n@MODEL_DIR@", 0) != "!") {
        raise "fail: wildcard directory segments";
    }
    first := viewerlist(sys, "@MODEL_DIR@", 0);
    second := viewerlist(sys, "@MODEL_DIR@", 10);
    if (len first < 2 || len second < 2 || first[0:2] != "1\n" || second[0:2] != "0\n") {
        raise "fail: pagination";
    }
    model := viewerread(sys, files, "@MODEL_DIR@/woman/woman.smd");
    if (len model < 70000 || model[0:11] != "kversion 1\n") {
        raise "fail: full model copy";
    }
    crystal := viewerread(sys, files, "@MODEL_DIR@/brilliant/brilliant.stl");
    if (len crystal < 100 || crystal[0:17] != "ksolid Brilliant\n" ||
        crystal[len crystal - 19:] != "endsolid Brilliant\n") {
        raise "fail: STL source copy";
    }
    # EN: Read beyond the former 4 MiB editor cap, save and reopen the tail.
    # RU: Прочитать больше прежних 4 МиБ, сохранить и проверить конец файла.
    path := "@MODEL_DIR@/large.txt";
    large := viewerread(sys, files, path);
    if (len large != 4194307 || large[len large-1] != 'Я' ||
        files->write(sys, "@BASE@/saved.as3", large[1:]) != Idefileops->Ok ||
        viewerread(sys, files, "@BASE@/saved.as3") != large) {
        raise "fail: large UTF-8 read/save";
    }
    sys->print("PASS large UTF-8 read, save and reopen\n");
    boat := viewerread(sys, files, "@MODEL_DIR@/boat/boat.obj");
    if (len boat < 100 || boat[0:3] != "k# ") {
        raise "fail: OBJ source copy";
    }
    if (viewerread(sys, files, "@MODEL_DIR@/space name.obj") != "kv 0 0 0\n" ||
        viewerread(sys, files, "@MODEL_DIR@/bad.txt") != "!" ||
        viewerread(sys, files, "@MODEL_DIR@") != "!" ||
        viewerlist(sys, "@MODEL_DIR@/woman/woman.smd", 0) != "!" ||
        viewerlist(sys, "@MODEL_DIR@/../models", 0) != "!") {
        raise "fail: checked read";
    }
    sys->print("PASS viewer file pages, real OBJ/STL/SMD, spaces, invalid UTF-8 and size\n");
}

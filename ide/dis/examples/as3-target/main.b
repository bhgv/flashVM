# Copyright (c) 2026 bhgv
# EN: Exact SWF target through the native compiler and revision-bound IDE.
# RU: Точная цель SWF из нативного компилятора и IDE с привязкой к ревизии.
implement As3TargetExample;
include "sys.m";
include "idecore.m";
include "ideworkspace.m";
include "idecompiler.m";
include "fircompiler.m";

As3TargetExample: module
{
    init: fn();
};

# EN: Copy the exact fixture bytes from a bounded local file.
# RU: Скопировать точные байты ограниченного файла примера.
read(sys: Sys, name: string): array of byte
{
    fd := sys->open(name, Sys->OREAD);
    if (fd == nil) {
        raise "fail: open " + name;
    }
    data := array[65536] of byte;
    count := sys->read(fd, data, len data);
    if (count < 1 || count == len data) {
        raise "fail: invalid fixture length " + name;
    }
    return data[:count];
}


# EN: Write a complete result to a new file in the fixture directory.
# RU: Записать целый результат в новый файл каталога примера.
write(sys: Sys, name: string, data: array of byte)
{
    fd := sys->create(name, Sys->OWRITE|Sys->OEXCL, 8r666);
    if (fd == nil || len data == 0 || sys->write(fd, data, len data) != len data) {
        raise "fail: export " + name;
    }
}


# EN: Execute one revision-bound Build request and read its published artifact.
# RU: Собрать точную ревизию и получить опубликованный результат.
build(owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request, path, text: string,
    inputs: array of (string, array of byte), target, optimize: int): (Idecompiler->Reply, array of byte)
{
    event := Idecore->Request(0, Idecore->Snapshot, 0, 0, 0, "", "", nil);
    replies := chan of Ideworkspace->Reply;
    pane := Ideworkspace->Request(1, Ideworkspace->Open, 0, path, text, event, 0, 0, "", 0, nil, 0, replies);
    owner <-= pane;
    opened := <-replies;
    if (opened.status != Ideworkspace->Ok) {
        raise "fail: open editor " + path;
    }
    builds := chan of Idecompiler->Reply;
    worker <-= Idecompiler->Request(1, Idecompiler->Build, opened.document, opened.core.revision,
        Fircompiler->AS3, target, optimize, path, inputs, builds);
    result := <-builds;
    pane.operation = Ideworkspace->Artifact;
    pane.document = opened.document;
    owner <-= pane;
    image := <-replies;
    pane.operation = Ideworkspace->Close;
    pane.revision = opened.core.revision;
    pane.force = 1;
    owner <-= pane;
    closed := <-replies;
    if (closed.status != Ideworkspace->Ok) {
        raise "fail: close editor " + path;
    }
    return (result, image.artifact);
}



# EN: Compare counted binary buffers, not string conversions of SWF.
# RU: Сравнить массивы байтов, не текстовые преобразования SWF.
equal(a, b: array of byte): int
{
    if (len a != len b) {
        return 0;
    }
    for (i := 0; i < len a; ++i) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}


# EN: Check all exact profiles including the optional ZWS backend.
# RU: Проверить точные профили, включая необязательный ZWS.
init()
{
    sys := load Sys Sys->PATH;
    core := load Idecore Idecore->PATH;
    workspace := load Ideworkspace Ideworkspace->PATH;
    compiler := load Idecompiler Idecompiler->PATH;
    native := load Fircompiler Fircompiler->PATH;
    if (sys == nil || core == nil || workspace == nil || compiler == nil || native == nil) {
        raise "fail: native AS3 target service unavailable";
    }
    owner := workspace->start(core);
    worker := compiler->start(workspace, owner);
    if (worker == nil) {
        raise "fail: Fircompiler worker unavailable";
    }

    path := "/source-tree/TargetDocument.as3";
    body := read(sys, path);
    dependency := ("/source-tree/demo/answer.as3", read(sys, "/source-tree/demo/answer.as3"));
    plan := ("/source-tree/TargetDocument.swlp", read(sys, "TargetDocument.swlp"));
    formats := "FCZ";
    # EN: Produce a wide word by runtime arithmetic, not a folded 32-bit shift.
    # RU: Вычислить широкое слово в runtime, не свёрткой 32-битного сдвига.
    high := 1;
    for (bit := 0; bit < 32; ++bit) {
        high *= 2;
    }
    wide := high + 13;
    if (wide <= 13) {
        raise "fail: native-cell wide-value fixture could not construct 2^32+13";
    }
    if (native->targetavailable(wide, Fircompiler->Fws)) {
        raise sys->sprint("fail: version %d narrowed by target query", wide);
    }
    if (native->targetavailable(13, high + Fircompiler->Cws)) {
        raise sys->sprint("fail: encoding %d narrowed by target query", high + Fircompiler->Cws);
    }
    if (native->targetavailable(36, Fircompiler->Cws) ||
        native->targetavailable(-1, Fircompiler->Fws)) {
        raise "fail: out-of-range version accepted";
    }
    if (compiler->as3target(12, Fircompiler->Zws, 0) != -1 ||
        compiler->as3target(36, Fircompiler->Cws, 0) != -1 ||
        compiler->as3target(35, Fircompiler->Zws, 0) < 0) {
        raise "fail: impossible worker target accepted";
    }
    (status, artifact, index, diagnostic, nil, nil, nil, nil, nil, nil) :=
        native->compileprojecttarget(0, 0, wide, Fircompiler->Fws,
            array of byte "invalid source", "/source-tree/absent.as3", nil);
    if (status != Fircompiler->Invalid || artifact != nil || index != nil || diagnostic == "") {
        raise "fail: invalid target was not rejected before source parsing";
    }

    line: int;
    file: string;
    for (scene := 0; scene < 2; ++scene) {
        inputs := array[] of {dependency};
        discovered: array of (string, array of byte);
        if (scene) {
            inputs = array[] of {dependency, plan};
            discovered = array[] of {plan};
        }
        for (optimize := 0; optimize < 2; ++optimize) {
            debug := 1;
            if (optimize) {
                debug = Fircompiler->ListSources;
            }
            (status, artifact, index, diagnostic, nil, nil, nil, nil, nil, nil) =
                native->compileproject(optimize, debug, body, path, inputs);
            legacyversion := 9 + scene;
            if (status != Fircompiler->Ok || len artifact < 8 ||
                artifact[0] != byte 'C' || artifact[3] != byte legacyversion || len index == 0) {
                raise "fail: legacy target changed " + diagnostic;
            }
            legacyindex := index;
            for (version := 9; version <= 35; ++version) {
                for (encoding := 0; encoding < 3; ++encoding) {
                    available := native->targetavailable(version, encoding);
                    if (encoding != Fircompiler->Zws && !available) {
                        raise "fail: FWS/CWS unexpectedly unavailable";
                    }
                    if (encoding == Fircompiler->Zws && version < 13 && available) {
                        raise "fail: ZWS accepted before SWF13";
                    }
                    (status, artifact, index, diagnostic, nil, line, nil, nil, file, nil) =
                        native->compileprojecttarget(optimize, debug, version, encoding, body, path, discovered);
                    if (!available) {
                        expected := Fircompiler->Invalid;
                        if (encoding == Fircompiler->Zws && version >= 13) {
                            expected = Fircompiler->Backend;
                        }
                        if (status != expected || artifact != nil || index != nil || diagnostic == "") {
                            raise "fail: missing exact target not rejected";
                        }
                        continue;
                    }
                    if (scene && version == 9) {
                        if (status != Fircompiler->Source || artifact != nil || index != nil ||
                            diagnostic == "" || file != "/source-tree/TargetDocument.swlp" || line != 1) {
                            raise "fail: pre-SWF10 scene target " + diagnostic;
                        }
                        continue;
                    }
                    if (status != Fircompiler->Ok || len artifact < 8 ||
                        artifact[0] != byte formats[encoding] || artifact[1] != byte 'W' ||
                        artifact[2] != byte 'S' || artifact[3] != byte version ||
                        !equal(index, legacyindex)) {
                        raise "fail: explicit target " + diagnostic;
                    }
                    (result, image) := build(owner, worker, path, string body, inputs,
                        compiler->as3target(version, encoding, debug), optimize);
                    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok ||
                        !equal(image, artifact) || !equal(result.debug, index)) {
                        raise "fail: revision-bound target " + result.diagnostic;
                    }
                    if (version >= 13) {
                        name := "single";
                        if (scene) {
                            name = "scene";
                        }
                        write(sys, sys->sprint("%d-%s-%d-%c.swf", version, name, optimize, formats[encoding]), image);
                    }
                }
            }
        }
    }
    builds := chan of Idecompiler->Reply;
    worker <-= Idecompiler->Request(2, Idecompiler->Shutdown, 0, 0, 0, 0, 0, "", nil, builds);
    stopped := <-builds;
    replies := chan of Ideworkspace->Reply;
    event := Idecore->Request(0, Idecore->Snapshot, 0, 0, 0, "", "", nil);
    owner <-= Ideworkspace->Request(2, Ideworkspace->Shutdown, 0, "", "", event, 0, 0, "", 0, nil, 1, replies);
    closed := <-replies;
    if (stopped.status != Ideworkspace->Ok || closed.status != Ideworkspace->Ok) {
        raise "fail: shutdown target owners";
    }
    sys->print("PASS native Dis AS3 exact targets and revision-bound worker ZWS=%d\n",
        native->targetavailable(13, Fircompiler->Zws));
}

# Copyright (c) 2026 bhgv
# EN: Compile multiple AS3 buffers through the production Dis IDE worker.
# RU: Скомпилировать несколько буферов AS3 через штатный worker Dis IDE.
implement ProjectExample;
include "sys.m";
include "idecore.m";
include "ideworkspace.m";
include "fircompiler.m";
include "idecompiler.m";

ProjectExample: module
{
    init: fn(); # Build and export the private verification artifacts.
};


# EN: Read one bounded source in the caller's fixture directory.
# RU: Прочитать один ограниченный исходник из каталога примера.
readsource(sys: Sys, name: string): array of byte
{
    file := sys->open(name, Sys->OREAD);
    if (file == nil) {
        raise "fail: cannot open AS3 fixture";
    }
    text := array[65537] of byte;
    count := sys->read(file, text, len text);
    if (count <= 0 || count == len text) {
        raise "fail: invalid AS3 fixture length";
    }
    return text[:count];
}


# EN: Write only admitted copies to a new file in the private test workspace.
# RU: Записать допущенные копии в новый файл отдельного тестового пространства.
emit(sys: Sys, name: string, data: array of byte)
{
    if (len data == 0) {
        raise "fail: empty compiled AS3 artifact " + name;
    }
    file := sys->create(name, Sys->OWRITE|Sys->OEXCL, 8r666);
    if (file == nil || sys->write(file, data, len data) != len data) {
        raise "fail: " + sys->sprint("export %s: %r", name);
    }
}


# EN: Request one job and consume the compiler worker's unique reply.
# RU: Запросить одну сборку и получить единственный ответ worker.
build(worker: chan of Idecompiler->Request, job: Idecompiler->Request): Idecompiler->Reply
{
    job.reply = chan of Idecompiler->Reply;
    worker <-= job;
    return <-job.reply;
}


# EN: Send a revision-bound command to the borrowed workspace owner.
# RU: Отправить заимствованному владельцу команду по ревизии.
work(owner: chan of Ideworkspace->Request, job: Ideworkspace->Request): Ideworkspace->Reply
{
    job.reply = chan of Ideworkspace->Reply;
    owner <-= job;
    return <-job.reply;
}


# EN: Exercise missing imports, a successful debug job, and an optimized build.
# RU: Проверить отсутствующий импорт, удачную отладочную и оптимизированную сборки.
init()
{
    sys := load Sys Sys->PATH;
    core := load Idecore Idecore->PATH;
    workspace := load Ideworkspace Ideworkspace->PATH;
    compiler := load Idecompiler Idecompiler->PATH;
    if (sys == nil || core == nil || workspace == nil || compiler == nil) {
        raise "fail: AS3 project worker unavailable";
    }
    owner := workspace->start(core);
    worker := compiler->start(workspace, owner);
    if (worker == nil) {
        raise "fail: Fircompiler unavailable";
    }
    mainpath := "/project/Main.as3";
    quote := "/project/shop/Quote.as3";
    unit := "/project/measures/UnitPrice.as3";
    sources := array[] of {(quote, readsource(sys, "Quote.as3")),
        (unit, readsource(sys, "UnitPrice.as3")),
        ("/project/Unrelated.as3", array of byte "package unused { public function other():Number { @ } }")};
    neutral := Idecore->Request(0, Idecore->Snapshot, 0, 0, 0, "", "", nil);
    entry := Ideworkspace->Request(1, Ideworkspace->Open, 0, mainpath, string readsource(sys, "Main.as3"),
        neutral, 0, 0, "", 0, nil, 0, nil);
    opened := work(owner, entry);
    if (opened.status != Ideworkspace->Ok) {
        raise "fail: could not open AS3 editor snapshot";
    }
    job := Idecompiler->Request(2, Idecompiler->Build, opened.document, opened.core.revision,
        Fircompiler->AS3, Fircompiler->DebugSwf, 0, mainpath, sources[:1], nil);
    result := build(worker, job);
    entry.operation = Ideworkspace->Artifact;
    entry.document = opened.document;
    image := work(owner, entry);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.file != quote || result.location.line != 6 ||
        len result.debug != 0 || len image.artifact != 0) {
        raise "fail: missing AS3 dependency was admitted or lost its source " + result.diagnostic;
    }

    job.id++;
    wrong := array[] of {sources[0], (unit, array of byte
        "package measures { public function unitPrice(value:Number):Number { return value; } }")};
    job.includes = wrong;
    result = build(worker, job);
    image = work(owner, entry);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.file != quote || result.location.line != 10 ||
        len image.artifact != 0) {
        raise "fail: cross-file AS3 arity mismatch was admitted " + result.diagnostic;
    }

    job.id++;
    broken := array[] of {sources[0], (unit, array of byte
        "package measures { public function unitPrice():Number { return ; } }")};
    job.includes = broken;
    result = build(worker, job);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.file != unit) {
        raise "fail: imported AS3 syntax error lost its own fixture path " + result.diagnostic;
    }

    job.id++;
    job.includes = sources;
    result = build(worker, job);
    image = work(owner, entry);
    if (result.status != Ideworkspace->Ok || result.compiler != Fircompiler->Ok ||
        len result.debug < 5 || string result.debug[:5] != "ABC1\n" || image.status != Ideworkspace->Ok) {
        raise "fail: AS3 project debug build " + result.diagnostic;
    }
    emit(sys, "Project-debug.swf", image.artifact);
    emit(sys, "Project-debug.sources", result.debug);

    job.id++;
    job.target = Fircompiler->Swf9;
    job.optimize = 1;
    result = build(worker, job);
    image = work(owner, entry);
    if (result.status != Ideworkspace->Ok || result.compiler != Fircompiler->Ok ||
        len result.debug != 0 || image.status != Ideworkspace->Ok) {
        raise "fail: AS3 project optimized build " + result.diagnostic;
    }
    emit(sys, "Project.swf", image.artifact);

    job.operation = Idecompiler->Shutdown;
    result = build(worker, job);
    entry.operation = Ideworkspace->Shutdown;
    entry.force = 1;
    closed := work(owner, entry);
    if (result.status != Ideworkspace->Ok || closed.status != Ideworkspace->Ok) {
        raise "fail: AS3 project owners did not shut down";
    }
    sys->print("PASS native AS3 project worker\n");
}

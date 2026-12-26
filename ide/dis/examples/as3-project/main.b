# Copyright (c) 2026 bhgv
# EN: Compile multiple AS3 buffers through the production Dis IDE worker.
# RU: Скомпилировать несколько буферов AS3 через штатный worker Dis IDE.
implement ProjectExample;
include "sys.m";
include "idecore.m";
include "ideworkspace.m";
include "fircompiler.m";
include "idecompiler.m";
include "idefileops.m";

ProjectExample: module
{
    init: fn(); # Build and export the private verification artifacts.
};


# EN/RU: Read a bounded fixture source. / Прочитать ограниченный исходник примера.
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


# EN: Release builds carry the selected paths, never source bodies. Check
# the header before export. The host checks every path byte and its order.
# RU: Обычная сборка возвращает выбранные пути без исходного текста.
# Проверить заголовок перед экспортом. Хост сверяет все байты путей и порядок.
pathsonly(index: array of byte): int
{
    return len index > 7 && string index[:7] == "PATHS1\n";
}


# EN/RU: Export the complete admitted image to a new file. / Экспортировать допущенный образ целиком.
emit(sys: Sys, name: string, data: array of byte)
{
    if (len data == 0) {
        raise "fail: empty compiled AS3 artifact " + name;
    }
    files := load Idefileops Idefileops->PATH;
    if (files == nil || files->writebytes(sys, name, data, 1) != Idefileops->Ok) {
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


# EN/RU: Send a revision-bound command. / Отправить команду по ревизии.
work(owner: chan of Ideworkspace->Request, job: Ideworkspace->Request): Ideworkspace->Reply
{
    job.reply = chan of Ideworkspace->Reply;
    owner <-= job;
    return <-job.reply;
}


# EN: Open a fresh document and build its exact revision through the same worker.
# RU: Открыть новый документ и собрать его точную ревизию тем же рабочим потоком.
documentjob(owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request,
    job: Idecompiler->Request, entry: Ideworkspace->Request, body: string): (Idecompiler->Reply, Ideworkspace->Reply)
{
    entry.operation = Ideworkspace->Open;
    entry.document = 0;
    entry.text = body;
    opened := work(owner, entry);
    if (opened.status != Ideworkspace->Ok) {
        raise "fail: could not open AS3 document class " + entry.path;
    }
    job.document = opened.document;
    job.revision = opened.core.revision;
    job.path = entry.path;
    result := build(worker, job);
    entry.document = opened.document;
    entry.operation = Ideworkspace->Artifact;
    image := work(owner, entry);
    entry.operation = Ideworkspace->Close;
    entry.revision = opened.core.revision;
    entry.force = 1;
    closed := work(owner, entry);
    if (closed.status != Ideworkspace->Ok) {
        raise "fail: could not close AS3 fixture " + entry.path;
    }
    return (result, image);
}


# EN: Verify failure leaves no artifact, then export debug and optimized documents.
# RU: Проверить отсутствие артефакта при ошибке, выгрузить отладочный и оптимизированный фильм.
documents(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request,
    job: Idecompiler->Request, entry: Ideworkspace->Request)
{
    job.target = Fircompiler->DebugSwf;
    job.optimize = 0;
    handler := "/project/demo/FrameArrival.as3";
    includes := job.includes;
    job.id++;
    entry.path = "/project/SpriteMisuse.as3";
    body := "package demo { public class Incorrect extends flash.display.Sprite {\n"
            + "public function Incorrect() { this.stop(); } } }\n";
    (result, image) := documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line != 2 || len result.debug != 0 ||
        len image.artifact != 0) {
        raise "fail: Sprite timeline method was admitted " + result.diagnostic;
    }

    job.id++;
    entry.path = "/project/BadConstructor.as3";
    body = "package demo { public class Incorrect extends flash.display.MovieClip {\npublic function WrongName() { super(); } } }\n";
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.location == nil ||
        result.location.line != 2 || len image.artifact != 0) {
        raise "fail: incorrect constructor name was admitted " + result.diagnostic;
    }

    job.id++;
    entry.path = "/project/BadFrameHandler.as3";
    body = string readsource(sys, "Document.as3");
    job.includes = array[] of {includes[0], includes[1], (handler, array of byte
        "package demo { public function frameArrival(arg:Number):Number { return arg; } }")};
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line != 30 || len image.artifact != 0) {
        raise "fail: incompatible frame callback was admitted " + result.diagnostic;
    }

    job.id++;
    job.includes = array[] of {includes[0], includes[1], (handler, readsource(sys, "FrameArrival.as3"))};
    entry.path = "/project/Document.as3";
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || len result.debug == 0) {
        raise "fail: AS3 document class debug build " + result.diagnostic;
    }
    emit(sys, "Document-debug.swf", image.artifact);
    emit(sys, "Document-debug.sources", result.debug);

    job.id++;
    job.target = Fircompiler->Swf9;
    job.optimize = 1;
    entry.path = "/project/Document-release.as3";
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || !pathsonly(result.debug)) {
        raise "fail: AS3 document class optimized build " + result.diagnostic;
    }
    emit(sys, "Document.paths", result.debug);
    emit(sys, "Document.swf", image.artifact);

    job.id++;
    job.includes = nil;
    entry.path = "/project/DefaultSprite.as3";
    body = "package { public class DefaultSprite extends flash.display.Sprite {} }";
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: implicit Sprite constructor build " + result.diagnostic;
    }
    emit(sys, "DefaultSprite.swf", image.artifact);

    entry.path = "/project/BoundButton.as3";
    body = string readsource(sys, "BoundButton.as3");
    targets := array[] of {Fircompiler->Swf9, Fircompiler->DebugSwf};
    outputs := array[] of {"BoundButton.swf", "BoundButton-debug.swf"};
    for (i := 0; i < len targets; i++) {
        job.id++;
        job.target = targets[i];
        job.optimize = i == 0;
        (result, image) = documentjob(owner, worker, job, entry, body);
        if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
            raise "fail: authored SimpleButton class build " + result.diagnostic;
        }
        emit(sys, outputs[i], image.artifact);
    }
}


# EN: Check delayed member binding and export both builds with ordinary IDE requests.
# RU: Проверить отложенное связывание членов и выгрузить две сборки штатными запросами IDE.
members(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request,
    job: Idecompiler->Request, entry: Ideworkspace->Request)
{
    job.target = Fircompiler->DebugSwf;
    job.optimize = 0;
    job.id++;
    entry.path = "/project/BadMember.as3";
    body := "package demo { public class BadMember extends flash.display.MovieClip {\n"
            + "public function BadMember() { this.step(); }\n"
            + "private function step(amount:Number):void { this.x = amount; } } }";
    (result, image) := documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line != 2 || len image.artifact != 0) {
        raise "fail: wrong AS3 instance method arity was admitted " + result.diagnostic;
    }

    job.id++;
    entry.path = "/project/BadSlot.as3";
    body = "package demo { public class BadSlot extends flash.display.MovieClip {\n"
           + "public function read():Number { return this.undeclared; } } }";
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line != 2 || len image.artifact != 0) {
        raise "fail: missing AS3 slot in secondary body was admitted " + result.diagnostic;
    }

    job.id++;
    entry.path = "/project/StatefulDocument.as3";
    body = string readsource(sys, "StatefulDocument.as3");
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || len result.debug == 0) {
        raise "fail: AS3 stateful document debug build " + result.diagnostic;
    }
    emit(sys, "StatefulDocument-debug.swf", image.artifact);
    emit(sys, "StatefulDocument-debug.sources", result.debug);

    job.id++;
    job.target = Fircompiler->Swf9;
    job.optimize = 1;
    entry.path = "/project/StatefulRelease.as3";
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || !pathsonly(result.debug)) {
        raise "fail: AS3 stateful document release build " + result.diagnostic;
    }
    emit(sys, "StatefulDocument.paths", result.debug);
    emit(sys, "StatefulDocument.swf", image.artifact);

    job.id++;
    entry.path = "/project/Sequence.as3";
    layoutpath := "/project/Sequence.swlp";
    includes := job.includes;
    job.includes = array[] of {includes[0], includes[1],
        (layoutpath, array of byte "SWLP1 24 2 A 00 F L second F E")};
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.file != layoutpath || len image.artifact != 0) {
        raise "fail: an AVM1 action was admitted to an AS3 movie " + result.diagnostic;
    }

    job.id++;
    entry.path = "/project/StatefulTimeline.as3";
    job.includes = array[] of {includes[0], includes[1],
        ("/project/StatefulTimeline.swlp", readsource(sys, "StatefulDocument.swlp"))};
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: AS3 timeline build " + result.diagnostic;
    }
    emit(sys, "StatefulDocument-labeled.swf", image.artifact);
}


# EN: Link a real SWC given as a named snapshot and as the entry's sibling.
# RU: Связать настоящий SWC как именованный снимок и как соседний файл входа.
libraries(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request,
    job: Idecompiler->Request, entry: Ideworkspace->Request)
{
    file := sys->open("StatefulLibrary.swc", Sys->OREAD);
    if (file == nil) {
        return;
    }
    librarypath := sys->fd2path(file);
    bytes := readsource(sys, "StatefulLibrary.swc");
    quote := ("/project/shop/Quote.as3", readsource(sys, "SwcQuote.as3"));
    job.target = Fircompiler->DebugSwf;
    job.optimize = 0;
    job.id++;
    entry.path = "/project/WrongSwcArity.as3";
    job.includes = array[] of {("/project/Price.swc", bytes)};
    body := "import measures.unitPrice;\ntrace(unitPrice(4));\n";
    (result, image) := documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line != 2 || len image.artifact != 0) {
        raise "fail: wrong SWC function arity was admitted " + result.diagnostic;
    }

    job.id++;
    entry.path = "/project/DuplicateSwc.as3";
    body = "import measures.unitPrice;\ntrace(unitPrice(4, 0.5));\n";
    job.includes = array[] of {("/project/Price.swc", bytes), ("/project/Duplicate.swc", bytes)};
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line != 1 || len image.artifact != 0) {
        raise "fail: duplicate SWC import was admitted " + result.diagnostic;
    }

    job.id++;
    entry.path = "/project/BadSwc.as3";
    job.includes = array[] of {("/project/Price.swc", array of byte "not an archive")};
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        len image.artifact != 0) {
        raise "fail: unreadable SWC was admitted " + result.diagnostic;
    }

    job.id++;
    stem := librarypath[:len librarypath - 4];
    entry.path = stem + ".as3";
    job.includes = array[] of {quote};
    body = string readsource(sys, "StatefulDocument.as3");
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || len result.debug == 0) {
        raise "fail: sibling SWC debug build " + result.diagnostic;
    }
    emit(sys, "Library-debug.swf", image.artifact);
    emit(sys, "Library-debug.sources", result.debug);

    job.id++;
    job.target = Fircompiler->Swf9;
    job.optimize = 1;
    entry.path = "/project/LibraryRelease.as3";
    job.includes = array[] of {quote, ("/project/Price.swc", bytes)};
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || !pathsonly(result.debug)) {
        raise "fail: explicit SWC optimized build " + result.diagnostic;
    }
    emit(sys, "Library.paths", result.debug);
    emit(sys, "Library.swf", image.artifact);

    job.id++;
    entry.path = "/project/LibraryTimeline.as3";
    job.includes = array[] of {quote, ("/project/Price.swc", bytes),
        ("/project/LibraryTimeline.swlp", readsource(sys, "StatefulDocument.swlp"))};
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: SWC timeline build " + result.diagnostic;
    }
    emit(sys, "Library-labeled.swf", image.artifact);
    sys->print("PASS native AS3 SWC project\n");
}


# EN: Build the native entry that starts the extension test in the SWC.
# RU: Собрать нативный вход для запуска проверки расширений из SWC.
cells(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request,
    job: Idecompiler->Request, entry: Ideworkspace->Request)
{
    (available, nil) := sys->stat("StaticCell.swc");
    if (available != 0) {
        return;
    }
    job.target = Fircompiler->Swf9;
    job.optimize = 1;
    job.id++;
    entry.path = "/project/NativeCells.as3";
    job.includes = array[] of {("/project/StaticCell.swc", readsource(sys, "StaticCell.swc"))};
    (result, image) := documentjob(owner, worker, job, entry, string readsource(sys, "NativeCells.as3"));
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: native live-cell SWC build " + result.diagnostic;
    }
    emit(sys, "Cells.swf", image.artifact);
}


# EN: Compile plain and debug films with defaults and check a prohibited parameter order.
# RU: Выпустить обычный и отладочный фильмы с умолчаниями и проверить неверный порядок.
defaults(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request,
    job: Idecompiler->Request, entry: Ideworkspace->Request)
{
    job.target = Fircompiler->DebugSwf;
    job.optimize = 0;
    job.includes = nil;
    entry.path = "/project/BadDefaults.as3";
    job.id++;
    bad := "package demo { public function invalid(first:Number = 1, second:Number):Number { return second; } }";
    (result, image) := documentjob(owner, worker, job, entry, bad);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line != 1 || len image.artifact != 0) {
        raise "fail: required parameter followed an optional parameter " + result.diagnostic;
    }

    entry.path = "/project/DefaultsDocument.as3";
    body := string readsource(sys, "DefaultsDocument.as3");
    job.includes = array[] of {("/project/demo/OptionalBase.as3", readsource(sys, "OptionalBase.as3")),
        ("/project/demo/Adjust.as3", readsource(sys, "Adjust.as3")),
        ("/project/demo/Observe.as3", readsource(sys, "Observe.as3")),
        ("/project/demo/Transfer.as3", readsource(sys, "Transfer.as3")),
        ("/project/demo/Payload.as3", readsource(sys, "Payload.as3")),
        ("/project/demo/payload/IValue.as3", readsource(sys, "IValue.as3"))};
    job.id++;
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: AS3 default arguments in Debug " + result.diagnostic;
    }
    emit(sys, "Defaults-debug.swf", image.artifact);
    emit(sys, "Defaults-debug.sources", result.debug);

    job.target = Fircompiler->Swf9;
    job.optimize = 1;
    job.id++;
    (result, image) = documentjob(owner, worker, job, entry, body);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: AS3 default arguments in Build " + result.diagnostic;
    }
    emit(sys, "Defaults.swf", image.artifact);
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
        !pathsonly(result.debug) || image.status != Ideworkspace->Ok) {
        raise "fail: AS3 project optimized build " + result.diagnostic;
    }
    emit(sys, "Project.paths", result.debug);
    emit(sys, "Project.swf", image.artifact);

    documents(sys, owner, worker, job, entry);
    members(sys, owner, worker, job, entry);
    libraries(sys, owner, worker, job, entry);
    cells(sys, owner, worker, job, entry);
    defaults(sys, owner, worker, job, entry);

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

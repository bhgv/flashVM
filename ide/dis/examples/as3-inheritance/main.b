# Copyright (c) 2026 bhgv
# EN: Exercise linked native AS3 inheritance and embedded Flex art through Dis IDE's worker.
# RU: Проверить наследование AS3 и ресурсы Flex через рабочий поток Dis IDE.
implement InheritanceExample;
include "sys.m";
include "idecore.m";
include "ideworkspace.m";
include "idecompiler.m";
include "fircompiler.m";

InheritanceExample: module
{
    init: fn(); # Build the caller's copied project fixtures.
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
    inputs: array of (string, array of byte), debug: int): (Idecompiler->Reply, array of byte)
{
    event := Idecore->Request(0, Idecore->Snapshot, 0, 0, 0, "", "", nil);
    replies := chan of Ideworkspace->Reply;
    pane := Ideworkspace->Request(1, Ideworkspace->Open, 0, path, text, event, 0, 0, "", 0, nil, 0, replies);
    owner <-= pane;
    opened := <-replies;
    if (opened.status != Ideworkspace->Ok) {
        raise "fail: open editor " + path;
    }
    target := Fircompiler->Swf9;
    if (debug) {
        target = Fircompiler->DebugSwf;
    }
    builds := chan of Idecompiler->Reply;
    worker <-= Idecompiler->Request(1, Idecompiler->Build, opened.document, opened.core.revision,
        Fircompiler->AS3, target, !debug, path, inputs, builds);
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


# EN: Require a located link error and an empty artifact for this source.
# RU: Потребовать ошибку связывания с координатами и пустой результат.
reject(owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request, path, body: string,
    inputs: array of (string, array of byte), reason: string)
{
    (result, bytes) := build(owner, worker, path, body, inputs, 1);
    if (result.compiler != Fircompiler->Source || result.status != Ideworkspace->BuildFailed ||
        result.location == nil || result.location.line <= 0 || len bytes ||
        len result.diagnostic < len reason || result.diagnostic[:len reason] != reason) {
        raise "fail: wrong AS3 diagnostic for " + path + " " + result.diagnostic;
    }
}


# EN: Build unopened dependencies, preserve editor precedence and reject a final override.
# RU: Собрать закрытые зависимости, сохранить приоритет редактора и отвергнуть override final.
discovery(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request)
{
    path := "/source-tree/demo/Discovered.as3";
    source := string read(sys, "Discovered.as3");
    for (debug := 0; debug <= 1; ++debug) {
        (result, image) := build(owner, worker, path, source, nil, debug);
        if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
            raise "fail: unopened AS3 dependencies " + result.diagnostic;
        }
        name := "Discovered.swf";
        if (debug) {
            name = "Discovered-debug.swf";
            write(sys, "Discovered-debug.sources", result.debug);
        }
        write(sys, name, image);
    }
    reject(owner, worker, "/source-tree/demo/BadFinal.as3",
        "package demo { import origin.DiscoveredBase; public class BadFinal extends DiscoveredBase {\n"
            + "public override function amount(value:Number = 2):Number { return value; } } }",
        nil, "invalid AS3 override");
    reject(owner, worker, "/source-tree/demo/BadFinalField.as3",
        "package demo { public class BadFinalField extends flash.display.Sprite { public final var field:Number; } }",
        nil, "final requires an AS3 method");
    reject(owner, worker, "/source-tree/demo/BadModifier.as3",
        "package demo { public class BadModifier extends flash.display.Sprite {\n"
            + "public final final function twice():void {} } }",
        nil, "duplicate AS3 member modifier");
    edited := array[] of {("/source-tree/related/measure.as", array of byte
        "package related { public function measure(value:Number):Number { return value * 5; } }")};
    (result, image) := build(owner, worker, path, source, edited, 0);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: AS3 editor precedence " + result.diagnostic;
    }
    write(sys, "Discovered-edited.swf", image);
}


# EN: Link a binary middle class against a discovered source base.
# RU: Связать промежуточный двоичный класс с найденной базой из исходника.
mixedbase(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request)
{
    binary := ("/source-tree/SourceBacked.swc", read(sys, "SourceBacked.swc"));
    entry := "/source-tree/demo/MixedBase.as3";
    source := "package demo { import mixed.SourceBacked; public class MixedBase extends SourceBacked {\n"
            + "public function MixedBase() { super(); this.bias = 5; trace(this.doubled()); } } }";
    for (debug := 0; debug <= 1; ++debug) {
        (result, image) := build(owner, worker, entry, source, array[] of {binary}, debug);
        if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
            raise "fail: SWC chain through source base " + result.diagnostic;
        }
        name := "MixedBase.swf";
        if (debug) {
            name = "MixedBase-debug.swf";
            write(sys, "MixedBase-debug.sources", result.debug);
        }
        write(sys, name, image);
    }
    cycle := ("/source-tree/mixed/AuthorBase.as", array of byte
        "package mixed { public class AuthorBase extends SourceBacked {} }");
    reject(owner, worker, entry, source, array[] of {binary, cycle}, "cyclic AS3 inheritance");
}


# EN: Build authored code over binary base archives and require early diagnostics about their signatures.
# RU: Собрать исходник поверх баз SWC и проверить раннюю диагностику их сигнатур.
binarybases(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request)
{
    root := ("/project/BinaryRoot.swc", read(sys, "BinaryRoot.swc"));
    base := ("/project/BinaryBase.swc", read(sys, "BinaryBase.swc"));
    inputs := array[] of {root, base};
    path := "/project/BinaryDocument.as3";
    source := string read(sys, "BinaryDocument.as3");
    reject(owner, worker, "/project/BadBinaryAncestry.as3",
        "package demo { import archive.BinaryBase; public class BadBinaryAncestry extends BinaryBase {} }",
        array[] of {base}, "missing ancestor of AS3 SWC superclass");
    reject(owner, worker, "/project/BadBinaryInterface.as3",
        "package demo { import archive.IBinaryScore; public class BadBinaryInterface implements IBinaryScore {} }",
        array[] of {base}, "missing ancestor of AS3 SWC interface");
    reject(owner, worker, "/project/BadBinaryArity.as3",
        "package demo { import archive.BinaryBase; public class BadBinaryArity extends BinaryBase {\n"
            + "public function BadBinaryArity() { super(0, 1); } } }",
        inputs, "wrong argument count for AS3 superclass constructor");
    reject(owner, worker, "/project/BadBinaryOverride.as3",
        "package demo { import archive.BinaryBase; public class BadBinaryOverride extends BinaryBase {\n"
            + "public override function stable():Number { return 0; } } }",
        inputs, "invalid AS3 override");
    reject(owner, worker, "/project/BadBinaryContract.as3",
        "package demo { import archive.IBinaryScore; public class BadBinaryContract implements IBinaryScore {\n"
            + "public function rate(factor:Number = 2):Number { return factor; }\n"
            + "protected function get balance():Number { return 0; } } }",
        inputs, "incompatible AS3 interface method balance");
    reject(owner, worker, "/project/BadProtectedOverride.as3",
        "package demo { import archive.BinaryBase; public class BadProtectedOverride extends BinaryBase {\n"
            + "public override function tune(amount:Number = 5):Number { return amount; } } }",
        inputs, "invalid AS3 override");
    (result, image) := build(owner, worker, path, source, inputs, 0);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: binary superclass build " + result.diagnostic;
    }
    write(sys, "BinaryDocument.swf", image);
    (result, image) = build(owner, worker, path, source, inputs, 1);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || len result.debug == 0) {
        raise "fail: binary superclass debug build " + result.diagnostic;
    }
    write(sys, "BinaryDocument-debug.swf", image);
    write(sys, "BinaryDocument-debug.sources", result.debug);
}


# EN: Publish both movies and the source index for one native project.
# RU: Выпустить оба фильма и индекс исходников одного нативного проекта.
projectfilms(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request,
    title: string, inputs: array of (string, array of byte))
{
    path := "/project/" + title + ".as3";
    body := string read(sys, title + ".as3");
    for (debug := 0; debug <= 1; ++debug) {
        (result, image) := build(owner, worker, path, body, inputs, debug);
        if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
            raise "fail: AS3 native project " + title + " " + result.diagnostic;
        }
        name := title + ".swf";
        if (debug) {
            name = title + "-debug.swf";
            write(sys, title + "-debug.sources", result.debug);
        }
        write(sys, name, image);
    }
}


# EN: Build release and Debug SWF 9 with native event bases and verify bad signatures.
# RU: Собрать обычный и отладочный SWF 9 с базами событий и проверить неверные сигнатуры.
events(sys: Sys, owner: chan of Ideworkspace->Request, worker: chan of Idecompiler->Request)
{
    path := "/project/EventDocument.as3";
    body := string read(sys, "EventDocument.as3");
    inputs := array[] of {
        ("/project/demo/NativeNotice.as3", read(sys, "NativeNotice.as3")),
        ("/project/demo/NativeProgress.as3", read(sys, "NativeProgress.as3")),
        ("/project/demo/NativeTimer.as3", read(sys, "NativeTimer.as3")),
        ("/project/demo/NativeFocus.as3", read(sys, "NativeFocus.as3")),
        ("/project/demo/NativeMouse.as3", read(sys, "NativeMouse.as3")),
        ("/project/demo/NativeKeyboard.as3", read(sys, "NativeKeyboard.as3")),
        ("/project/demo/NativeRelay.as3", read(sys, "NativeRelay.as3")),
        ("/project/demo/NativeMouseChild.as3", read(sys, "NativeMouseChild.as3"))
    };
    projectfilms(sys, owner, worker, "EventDocument", inputs);
    projectfilms(sys, owner, worker, "TextDocument", array[] of {
        ("/project/demo/NativeText.as3", read(sys, "NativeText.as3")),
        ("/project/demo/NativeError.as3", read(sys, "NativeError.as3")),
        ("/project/demo/NativeAsyncError.as3", read(sys, "NativeAsyncError.as3")),
        ("/project/demo/NativeIOError.as3", read(sys, "NativeIOError.as3")),
        ("/project/demo/NativeSecurityError.as3", read(sys, "NativeSecurityError.as3")),
        ("/project/demo/NativeData.as3", read(sys, "NativeData.as3")),
        ("/project/demo/NativeIME.as3", read(sys, "NativeIME.as3")),
        ("/project/demo/NativeFullScreen.as3", read(sys, "NativeFullScreen.as3"))
    });
    projectfilms(sys, owner, worker, "PayloadDocument", array[] of {
        ("/project/demo/NativeActivity.as3", read(sys, "NativeActivity.as3")),
        ("/project/demo/NativeHTTPStatus.as3", read(sys, "NativeHTTPStatus.as3")),
        ("/project/demo/NativeStatus.as3", read(sys, "NativeStatus.as3")),
        ("/project/demo/NativeContextMenu.as3", read(sys, "NativeContextMenu.as3")),
        ("/project/demo/NativeNetFilter.as3", read(sys, "NativeNetFilter.as3")),
        ("/project/demo/NativeNetStatus.as3", read(sys, "NativeNetStatus.as3")),
        ("/project/demo/NativeSync.as3", read(sys, "NativeSync.as3"))
    });
    (mousepath, mousebody) := inputs[4];
    inputs[4] = (mousepath, array of byte (
        "package demo { import flash.events.MouseEvent; public class NativeMouse extends MouseEvent {\n"
        + "public function NativeMouse() { super(\"sample\", true, false, 2, 4, null, true, false, true, true, 17, 1); } } }"));
    reject(owner, worker, path, body, inputs, "too many arguments in the scalar AS3 call");
    inputs[4] = (mousepath, array of byte (
        "package demo { import flash.events.MouseEvent; public class NativeMouse extends MouseEvent {\n"
        + "public function NativeMouse() { super(\"sample\"); }\n"
        + "override public function get delta():Number { return 1; } } }"));
    reject(owner, worker, path, body, inputs, "invalid AS3 override: delta");
    inputs[4] = (mousepath, array of byte (
        "package demo { import flash.events.MouseEvent; public class NativeMouse extends MouseEvent {\n"
        + "public function NativeMouse() { super(\"sample\"); }\n"
        + "override public function set stageX(value:Number):void {} } }"));
    reject(owner, worker, path, body, inputs, "invalid AS3 override: stageX");
    inputs[4] = (mousepath, mousebody);
    (focuspath, focusbody) := inputs[3];
    inputs[3] = (focuspath, array of byte (
        "package demo { import flash.events.FocusEvent; public class NativeFocus extends FocusEvent {\n"
        + "public function NativeFocus() { super(\"focusIn\", true, false, null, true, 13, 1); } } }"));
    reject(owner, worker, path, body, inputs, "wrong argument count for AS3 superclass constructor");
    inputs[3] = (focuspath, focusbody);
    (noticepath, nil) := inputs[0];
    inputs[0] = (noticepath, array of byte (
        "package demo { import flash.events.Event; public class NativeNotice extends Event {\n"
        + "public function NativeNotice(label:String, count:int) { super(label); }\n"
        + "override public function clone():String { return \"bad\"; } } }"));
    reject(owner, worker, path, body, inputs, "invalid AS3 override: clone");
    inputs[0] = (noticepath, array of byte (
        "package demo { import flash.events.Event; public class NativeNotice extends Event {\n"
        + "public function NativeNotice(label:String, count:int) { super(); } } }"));
    reject(owner, worker, path, body, inputs, "wrong argument count for AS3 superclass constructor");
}


# EN: Check error paths, then build debug, optimized and authored-timeline films.
# RU: Проверить отказы и собрать отладочный, оптимизированный и авторский фильмы.
init()
{
    sys := load Sys Sys->PATH;
    core := load Idecore Idecore->PATH;
    workspace := load Ideworkspace Ideworkspace->PATH;
    compiler := load Idecompiler Idecompiler->PATH;
    if (sys == nil || core == nil || workspace == nil || compiler == nil) {
        raise "fail: native AS3 worker unavailable";
    }
    owner := workspace->start(core);
    worker := compiler->start(workspace, owner);
    if (worker == nil) {
        raise "fail: Fircompiler unavailable";
    }
    discovery(sys, owner, worker);
    events(sys, owner, worker);
    geometry := array[] of {
        ("/project/demo/NativeGeometryRoot.as3", read(sys, "NativeGeometryRoot.as3"))
    };
    projectfilms(sys, owner, worker, "GeometryDocument", geometry);
    projectfilms(sys, owner, worker, "TextMetricsDocument", nil);
    reject(owner, worker, "/project/BadContainer.as3",
        "package demo { public class BadContainer extends flash.display.Sprite {\n"
        + "public function BadContainer() { super(); this.addChildAt(null); } } }",
        nil, "wrong argument count for AS3 document method");

    reject(owner, worker, "/project/MissingBase.as3",
        "package scene {\n public class MissingBase extends Missing {} }", nil, "missing AS3 superclass source");
    reject(owner, worker, "/project/EmptyScene.as3", "trace(1);",
        array[] of {("/project/EmptyScene.swlp", array[0] of byte)}, "invalid scene plan");
    reject(owner, worker, "/project/Cycle.as3", "package scene {\n public class Cycle extends Loop {} }",
        array[] of {("/project/Loop.as3", array of byte "package scene {\n public class Loop extends Cycle {} }")},
        "cyclic AS3 inheritance");
    reject(owner, worker, "/project/FinalBase.as3", "package scene {\n public class FinalBase extends Closed {} }",
        array[] of {("/project/Closed.as3", array of byte
            "package scene { public final class Closed extends flash.display.MovieClip {} }")},
        "cannot extend final AS3 class");
    base := ("/project/scene/SceneBase.as3", read(sys, "SceneBase.as3"));
    reject(owner, worker, "/project/WrongOverride.as3",
        "package scene { public class WrongOverride extends SceneBase {\n"
            + "public override function price(q:Number):Number { return q; } } }",
        array[] of {base}, "invalid AS3 override");
    reject(owner, worker, "/project/WrongTimeline.as3",
        "package scene { public class WrongTimeline extends SpriteBase {\n"
            + "public function WrongTimeline() { this.stop(); } } }",
        array[] of {("/project/SpriteBase.as3", array of byte
            "package scene { public class SpriteBase extends flash.display.Sprite {} }")},
        "AS3 document member is unavailable");

    inputs := array[] of {
        ("/project/scene/ScenePrices.as3", read(sys, "ScenePrices.as3")), base,
        ("/project/shop/Quote.as3", read(sys, "SwcQuote.as3")),
        ("/project/Price.swc", read(sys, "StatefulLibrary.swc")),
        ("/project/Art.swc", read(sys, "Tile.swc"))
    };
    body := string read(sys, "InheritedDocument.as3");
    (result, image) := build(owner, worker, "/project/InheritedDocument.as3", body, inputs, 1);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || len result.debug == 0) {
        raise "fail: inherited AS3 debug build " + result.diagnostic;
    }
    write(sys, "Inherited-debug.swf", image);
    write(sys, "Inherited-debug.sources", result.debug);
    (result, image) = build(owner, worker, "/project/InheritedRelease.as3", body, inputs, 0);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: inherited AS3 release build " + result.diagnostic;
    }
    write(sys, "Inherited.swf", image);
    scene := ("/project/InheritedTimeline.swlp", read(sys, "StatefulDocument.swlp"));
    timeline := array[] of {inputs[0], inputs[1], inputs[2], inputs[3], inputs[4], scene};
    (result, image) = build(owner, worker, "/project/InheritedTimeline.as3", body, timeline, 0);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: inherited AS3 timeline build " + result.diagnostic;
    }
    write(sys, "Inherited-labeled.swf", image);

    (result, image) = build(owner, worker, "/project/EagerArt.as3",
        "import art.assetScore;\ntrace(assetScore());\n", array[] of {inputs[4]}, 0);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: eager AS3 art build " + result.diagnostic;
    }
    write(sys, "Inherited-eager.swf", image);

    numericbody := "package demo { public class NumericBase extends flash.display.MovieClip {\n"
        + "public var value:Number;\n"
        + "public function NumericBase(a:Number,b:Number) { this.value = a+b; } } }";
    numeric := ("/project/demo/NumericBase.as3", array of byte numericbody);
    reject(owner, worker, "/project/MissingArguments.as3",
        "package demo { public class MissingArguments extends NumericBase {} }",
        array[] of {numeric}, "wrong argument count for AS3 superclass constructor");
    reject(owner, worker, "/project/RequiredRoot.as3", numericbody, nil,
        "AS3 document constructor must accept zero arguments");
    reading := ("/project/rules/IReading.as3", read(sys, "IReading.as3"));
    scoring := ("/project/rules/IScore.as3", read(sys, "IScore.as3"));
    reject(owner, worker, "/project/WrongInterface.as3",
        "package rules { public class WrongInterface implements IReading {\n"
            + "public function total(arg:Number=0, label:String=null):Number { return arg; } } }",
        array[] of {reading}, "incompatible AS3 interface method");
    reject(owner, worker, "/project/UnknownInterface.as3",
        "package rules { public class UnknownInterface implements Missing {} }",
        nil, "missing AS3 interface source");
    reject(owner, worker, "/project/IBadAccessor.as3",
        "package rules { public interface IBadAccessor { function get amount(x:Number):Number; } }",
        nil, "invalid AS3 accessor signature");
    reject(owner, worker, "/project/MissingSetter.as3",
        "package rules { public class MissingSetter implements IReading {\n"
            + "public function total(enabled:Boolean=true, label:String=null):Number { return 1; }\n"
            + "public function setReading(next:Number):void {}\n"
            + "public function get amount():Number { return 1; } } }",
        array[] of {reading}, "incompatible AS3 interface method amount");
    reject(owner, worker, "/project/DuplicateInterface.as3",
        "package rules { public class DuplicateInterface implements IReading, rules.IReading {} }",
        array[] of {reading}, "duplicate AS3 interface");
    reject(owner, worker, "/project/ILoop.as3",
        "package rules { public interface ILoop extends IAgain {} }",
        array[] of {("/project/IAgain.as3", array of byte
            "package rules { public interface IAgain extends ILoop {} }")},
        "cyclic AS3 interface inheritance");
    rules := array[] of {numeric,
        ("/project/rules/Score.as3", read(sys, "Score.as3")),
        ("/project/rules/RuleBase.as3", read(sys, "RuleBase.as3")), reading, scoring,
        ("/project/RuleScore.swc", read(sys, "RuleScore.swc"))};
    constructorbody := "package demo { import rules.Score; import art.ruleScore;\n"
        + "public class Constructors extends NumericBase {\n"
        + "public function Constructors() { super(30,18); this.gotoAndStop(1);\n"
        + "trace(this.value + ruleScore(9,4)); } } }";
    (result, image) = build(owner, worker, "/project/Constructors.as3", constructorbody, rules, 0);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: native numeric constructor build " + result.diagnostic;
    }
    write(sys, "Constructors.swf", image);
    (result, image) = build(owner, worker, "/project/Constructors.as3", constructorbody, rules, 1);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok || len result.debug == 0) {
        raise "fail: native interface debug build " + result.diagnostic;
    }
    write(sys, "Constructors-debug.swf", image);
    write(sys, "Constructors-debug.sources", result.debug);

    cells := array[] of {
        ("/project/demo/NativeCellBase.as3", read(sys, "NativeCellBase.as3")),
        ("/project/demo/ICellRunner.as3", read(sys, "ICellRunner.as3")),
        ("/project/StaticCell.swc", read(sys, "StaticCell.swc"))
    };
    (result, image) = build(owner, worker, "/project/NativeCellEntry.as3",
        string read(sys, "NativeCellEntry.as3"), cells, 0);
    if (result.compiler != Fircompiler->Ok || result.status != Ideworkspace->Ok) {
        raise "fail: inherited AS3 StyxRPC build " + result.diagnostic;
    }
    write(sys, "InheritedCells.swf", image);
    (withbinary, nil) := sys->stat("BinaryBase.swc");
    if (withbinary >= 0) {
        binarybases(sys, owner, worker);
    }
    (withmixed, nil) := sys->stat("SourceBacked.swc");
    if (withmixed >= 0) {
        mixedbase(sys, owner, worker);
    }

    builds := chan of Idecompiler->Reply;
    worker <-= Idecompiler->Request(2, Idecompiler->Shutdown, 0, 0, 0, 0, 0, "", nil, builds);
    result = <-builds;
    replies := chan of Ideworkspace->Reply;
    event := Idecore->Request(0, Idecore->Snapshot, 0, 0, 0, "", "", nil);
    owner <-= Ideworkspace->Request(2, Ideworkspace->Shutdown, 0, "", "", event, 0, 0, "", 0, nil, 1, replies);
    closed := <-replies;
    if (result.status != Ideworkspace->Ok || closed.status != Ideworkspace->Ok) {
        raise "fail: shutdown inheritance test owners";
    }
    sys->print("PASS native AS3 inheritance and SWC resources\n");
}

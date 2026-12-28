# Copyright (c) 2026 bhgv
# EN: Drive the real desktop input and SVG pane owners with private brush fixtures.
# RU: Проверить штатный ввод рабочего стола и владельцев SVG на тестовых мазках.

Brushfile: con "Brush.svg"; # Private session output / Результат отдельного сеанса.
Brushsource: con "<svg><rect x=\"600\" y=\"50\" width=\"80\" height=\"60\" fill=\"#229955\"/></svg>"; # Baseline / Образец.
Brushpath: con "M 40 60 L 90 60 L 90 105 L 40 105 Z"; # Closed contour / Замкнутый контур.
Scenehead: con "<svg>\n  <metadata id=\"flashvm-scene-v1\">\nL|Actor|1\nK|1\n"; # Layer and first key / Слой и первый ключ.
Scenetail: con "</metadata>\n</svg>"; # End of scene / Конец сцены.
Brushsplit: con 17; # ASCII bytes in first piece / Байт ASCII в первом фрагменте.
Refused, Partial, Complete: con iota; # Expected assembly result / Ожидаемый результат сборки.


# EN: Send the generation header and any timeline catalog fragments to the fixture's receiver.
# Signal ready only after the receiver has taken the last fragment.
# RU: Передать получателю заголовок поколения и фрагменты каталога таймлайна.
# Сообщить о готовности после передачи последнего фрагмента.
publishbrushpane(desktop: ref DesktopState, owner: chan of Idedeskpane->Request,
                 output: chan of array of byte, ready: chan of int)
{
    textmetadata(desktop.codec, output, desktop.view.ticket, 1, owner, desktop.textowners,
        desktop.textids, desktop.shown[0], 1, "", 0, 0, 0);
    ready <-= 1;
}


# EN: Open slot one, then consume its complete vector announcement on a separate channel.
# RU: Открыть первый слот и принять его объявление SVG целиком через отдельный канал.
openbrushpane(desktop: ref DesktopState, source: string)
{
    owner := desktop.panes->start(desktop.panes->Vector, Brushfile, source);
    if (owner == nil) {
        raise "fail: open brush fixture pane";
    }
    desktop.windows[0] = owner;
    desktop.shown[0] = panecall(owner, desktop.panes->Snapshot, "paired-as3", nil);
    output := chan of array of byte;
    ready := chan of int;
    spawn publishbrushpane(desktop, owner, output, ready);
    header := 0;
    for (;;) {
        alt {
        <-ready =>
            if (!header) {
                raise "fail: missing brush pane generation";
            }
            return;
        bytes := <-output =>
            (valid, event) := desktop.codec->decode(bytes);
            if (!valid || event.code != desktop.desk->VectorView ||
                event.flags != desktop.view.ticket || event.first != 1 ||
                event.second != desktop.shown[0].revision || event.text == "" ||
                (event.text[0] == 'm') != header) {
                raise "fail: incorrect brush pane announcement";
            }
            header = 1;
        }
    }
}


# EN: Read the private saved SVG or fail on I/O errors; no document state is changed.
# RU: Прочитать сохранённый тестовый SVG или прервать проверку при ошибке ввода-вывода.
readbrushsvg(desktop: ref DesktopState): string
{
    (status, svg) := desktop.files->read(desktop.sys, Brushfile, Idevector->MaxSVG);
    if (status != Idefileops->Ok) {
        raise "fail: read saved brush SVG";
    }
    return svg;
}


# EN: Save the current pane and return its exact source and revision.
# RU: Сохранить SVG текущей панели и вернуть точный исходник и ревизию.
savebrushsvg(desktop: ref DesktopState): Idedeskpane->Reply
{
    owner := desktop.windows[0];
    source := panecall(owner, desktop.panes->FetchSource, "", nil);
    saved := panecall(owner, desktop.panes->Save, Brushfile, nil);
    if (source.status != Idecore->Ok || saved.status != Idecore->Ok || source.transfer != readbrushsvg(desktop)) {
        raise "fail: save brush SVG";
    }
    return source;
}


# EN: Compare live revision, serialized SVG and on-disk bytes against the saved baseline.
# RU: Сверить текущую ревизию, сериализованный SVG и файл с сохранённым образцом.
checkbrushunchanged(desktop: ref DesktopState, before: Idedeskpane->Reply, scenario: string)
{
    after := panecall(desktop.windows[0], desktop.panes->FetchSource, "", nil);
    if (after.status != Idecore->Ok || after.revision != before.revision ||
        after.transfer != before.transfer || readbrushsvg(desktop) != before.transfer) {
        raise "fail: brush changed SVG after " + scenario;
    }
}


# EN: Put a checked fixture envelope on the private input channel.
# RU: Поместить проверенный конверт тестового события во входной канал.
queuebrushevent(desktop: ref DesktopState, event: ref Uibridge->Message)
{
    (valid, wire) := desktop.codec->encode(event);
    if (!valid) {
        raise "fail: encode brush fixture";
    }
    desktop.input <-= wire;
}


# EN: Submit one piece with the supplied ticket, generation, revision and byte offset.
# Use marker and payload for the contour header; dispatch the piece and check assembly.
# RU: Передать фрагмент с заданными билетом, поколением, ревизией и смещением.
# Составить заголовок по marker и payload, передать событие и проверить сборку.
brushpiece(desktop: ref DesktopState, ticket, generation, revision, offset: int, marker, payload, piece: string, expected: int)
{
    codec := desktop.codec;
    desk := desktop.desk;
    text := codec->hexword(1) + codec->hexword(revision) + codec->hexword(offset) +
        codec->hexword(len payload) + marker + piece;
    queuebrushevent(desktop, ref Uibridge->Message(codec->Request, 1, desk->InkStroke, ticket, generation, 0, text));
    if (expected == Partial) {
        queuebrushevent(desktop, ref Uibridge->Message(codec->Request, 1, desk->AnimationClock, 0, 0, 0, ""));
    }
    (event, stroke) := recvdesktopinput(desktop);
    want := desk->InkStroke;
    if (expected == Partial) {
        want = desk->AnimationClock;
    }
    if (event == nil || event.code != want || (stroke != nil) != (expected == Complete) ||
        (desktop.inktransfer != nil) != (expected == Partial) || !handlecapture(desktop, event, stroke)) {
        raise "fail: brush assembly at offset " + string offset + " with ticket " + string ticket;
    }
}


# EN: Require a complete but obsolete write to be explicitly refused for slot one.
# RU: Проверить явный отказ первому слоту после сборки устаревшей передачи.
checkbrushrefusal(desktop: ref DesktopState)
{
    alt {
    wire := <-desktop.output =>
        (valid, reply) := desktop.codec->decode(wire);
        if (!valid || reply.code != desktop.desk->InputAck || reply.flags != desktop.view.ticket ||
            reply.first != 1 || reply.second != 1) {
            raise "fail: incorrect brush refusal";
        }
    * =>
        raise "fail: missing brush refusal";
    }
}


# EN: Supply private channels to the production receive/dispatch loop. Only the
# test thread enqueues events; pane owners provide actual snapshots and Save.
# RU: Подключить отдельные каналы к штатному приёму и обработке. События
# ставит один поток теста, снимки и сохранение выполняют владельцы панелей.
brushdesktop(): ref DesktopState
{
    desktop := ref DesktopState;
    desktop.sys = load Sys Sys->PATH;
    desktop.codec = load Uibridge Uibridge->PATH;
    desktop.panes = load Idedeskpane Idedeskpane->PATH;
    desktop.desk = load Idedesktop Idedesktop->PATH;
    desktop.files = load Idefileops Idefileops->PATH;
    if (desktop.codec == nil || desktop.panes == nil || desktop.desk == nil || desktop.files == nil) {
        raise "fail: brush fixture modules";
    }
    desktop.paired = 1;
    desktop.view.ticket = 5;
    desktop.windows = array[1] of chan of Idedeskpane->Request;
    desktop.shown = array[1] of Idedeskpane->Reply;
    desktop.textowners = array[1] of chan of Idedeskpane->Request;
    desktop.textids = array[1] of {0};
    desktop.input = chan[2] of array of byte;
    desktop.output = chan[1] of array of byte;
    desktop.notices = chan of int;
    desktop.parkednotices = chan of int;
    desktop.terminalnotices = chan of int;
    desktop.quietticks = chan of int;
    desktop.scriptnotices = chan of ref Scriptfault;
    desktop.parkedfaults = chan of ref Scriptfault;
    desktop.debuganswers = chan of Idedebug->Reply;
    desktop.profileanswers = chan of Idedebug->Reply;
    desktop.previewanswers = chan of ref VectorPreview;
    desktop.textjobs = chan of ref PairedText;
    desktop.drawing = 0;
    desktop.pointing = 0;
    desktop.modal = 0;
    desktop.closing = 0;
    desktop.debugattached = 0;
    return desktop;
}


# EN: Isolate generation, revision, kind, fragment order and ticket faults for marker.
# Start from source, replace it with edited, and save a valid retry through the same owner.
# RU: Проверить по отдельности поколение, ревизию, тип панели, порядок и билет.
# Для marker заменить source на edited и сохранить исправный мазок тем же владельцем.
checkbrushformat(marker, payload, source, edited: string)
{
    desktop := brushdesktop();
    panes := desktop.panes;
    oldticket := desktop.view.ticket - 1;
    head := payload[:Brushsplit];
    tail := payload[Brushsplit:];
    openbrushpane(desktop, source);
    before := savebrushsvg(desktop);
    generation := desktop.textids[0];
    revision := before.revision;
    brushpiece(desktop, oldticket, generation, revision, 0, marker, payload, head, Partial);

    if (panecall(desktop.windows[0], panes->Shutdown, "", nil).status != Idecore->Ok) {
        raise "fail: close brush fixture pane";
    }
    desktop.windows[0] = nil;
    openbrushpane(desktop, source);
    if (desktop.textids[0] == generation || desktop.shown[0].revision != revision) {
        raise "fail: reopened pane must preserve revision and change generation";
    }
    brushpiece(desktop, oldticket, generation, revision, Brushsplit, marker, payload, tail, Complete);
    checkbrushrefusal(desktop);
    checkbrushunchanged(desktop, before, "closing and reopening the slot");
    generation = desktop.textids[0];

    brushpiece(desktop, oldticket, generation, revision, 0, marker, payload, head, Partial);
    changed := panecall(desktop.windows[0], panes->SyncSource, edited,
        ref Uibridge->Message(desktop.codec->Request, 1, 1, revision, 0, 0, ""));
    if (changed.status != Idecore->Ok || changed.revision != revision + 1) {
        raise "fail: change brush fixture revision";
    }
    desktop.shown[0] = panecall(desktop.windows[0], panes->Snapshot, "paired-as3", nil);
    before = savebrushsvg(desktop);
    brushpiece(desktop, oldticket, generation, revision, Brushsplit, marker, payload, tail, Complete);
    checkbrushrefusal(desktop);
    checkbrushunchanged(desktop, before, "advancing the SVG revision");
    revision = before.revision;

    desktop.shown[0].kind = panes->Editor;
    brushpiece(desktop, oldticket, generation, revision, 0, marker, payload, payload, Complete);
    checkbrushrefusal(desktop);
    checkbrushunchanged(desktop, before, "a nonvector pane snapshot");
    desktop.shown[0].kind = panes->Vector;

    for (delta := -1; delta <= 1; delta += 2) {
        brushpiece(desktop, oldticket, generation, revision, 0, marker, payload, head, Partial);
        brushpiece(desktop, oldticket, generation, revision, Brushsplit + delta, marker, payload, tail[1:], Refused);
        brushpiece(desktop, oldticket, generation, revision, Brushsplit, marker, payload, tail, Refused);
        checkbrushunchanged(desktop, before, "a fragment overlap or gap");
    }
    brushpiece(desktop, oldticket, generation, revision, 0, marker, payload, head, Partial);
    brushpiece(desktop, desktop.view.ticket, generation, revision, Brushsplit, marker, payload, tail, Refused);
    brushpiece(desktop, oldticket, generation, revision, Brushsplit, marker, payload, tail, Refused);
    checkbrushunchanged(desktop, before, "a different ticket mid-transfer");
    brushpiece(desktop, desktop.view.ticket + 1, generation, revision, 0, marker, payload, payload, Refused);
    brushpiece(desktop, 0, generation, revision, 0, marker, payload, payload, Refused);
    checkbrushunchanged(desktop, before, "a future or zero ticket");

    brushpiece(desktop, oldticket, generation, revision, 0, marker, payload, head, Partial);
    brushpiece(desktop, oldticket, generation, revision, Brushsplit, marker, payload, tail, Complete);
    after := savebrushsvg(desktop);
    if (after.revision != revision + 1 || after.transfer == before.transfer) {
        raise "fail: valid retry did not save exactly one brush edit";
    }
    if (panecall(desktop.windows[0], panes->Save, "Brush-" + marker + ".svg", nil).status != Idecore->Ok) {
        raise "fail: save recovered brush fixture";
    }
    if (panecall(desktop.windows[0], panes->Shutdown, "", nil).status != Idecore->Ok) {
        raise "fail: retire brush fixture pane";
    }
    desktop.sys->print("PASS desktop brush admission and saved SVG %s\n", marker);
}


# EN: Run the same admission checks for ordinary SVG and timeline contours.
# RU: Проверить одинаковые условия допуска для обычного SVG и таймлайна.
checkbrushadmission()
{
    checkbrushformat("h", "0000000245ac40" + Brushpath, Brushsource, "<svg/>");
    # EN/RU: Hex encoding of @00000001Actor: / шестнадцатеричное представление экспозиции.
    exposure := "0000000f4030303030303030314163746f723a";
    art := "P|actor|0|16711680|0|1|~|M 160 160 L 280 160 L 280 280 L 160 280 Z\n";
    checkbrushformat("j", exposure + "00245ac4" + Brushpath,
        Scenehead + art + Scenetail, Scenehead + Scenetail);
}

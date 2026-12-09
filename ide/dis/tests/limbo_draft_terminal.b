# Copyright (c) 2026 bhgv
# EN: Exercise an in-memory Limbo run through the IDE terminal owner's protocol.
# RU: Проверить запуск Limbo из памяти через протокол терминала IDE.
implement DraftTerminal;
include "sys.m";
include "uibridge.m";
include "idecore.m";
include "fircompiler.m";
include "idedeskpane.m";
include "ideterminal.m";

DraftTerminal: module { init: fn(); };


# EN: Send a request to the borrowed terminal and return its one acknowledgement.
# RU: Передать запрос заимствованному терминалу и вернуть его подтверждение.
request(pane: chan of Idedeskpane->Request, operation: int, text: string): Idedeskpane->Reply
{
    reply := chan of Idedeskpane->Reply;
    pane <-= Idedeskpane->Request(1, operation, text, nil, reply);
    return <-reply;
}


# EN: Build a program without saving and verify stdout, stderr, UTF-8 input,
# EOF and cancellation via two independent run panes.
# RU: Собрать программу без сохранения и проверить stdout, stderr, ввод UTF-8,
# EOF и отмену через два независимых окна запуска.
init()
{
    sys := load Sys Sys->PATH;
    compiler := load Fircompiler Fircompiler->PATH;
    terminal := load Ideterminal Ideterminal->PATH;
    source := "implement Draft; include \"sys.m\"; Draft: module { init: fn(); };\n" +
        "init() { sys := load Sys Sys->PATH; in := sys->fildes(0); b := array[128] of byte; " +
        "sys->print(\"ready\\n\"); sys->fprint(sys->fildes(2), \"stderr\\n\"); " +
        "for (;;) { n := sys->read(in, b, len b); if (n <= 0) { break; } sys->print(\"got %s\", string b[:n]); } " +
        "sys->print(\"EOF\\n\"); }\n";
    path := "/NeverWritten.b";
    (status, image, nil, message, nil, nil, nil, nil, nil, nil) :=
        compiler->compile(Fircompiler->Limbo, Fircompiler->Dis, 0, array of byte source, path);
    if (status != Fircompiler->Ok) {
        raise "fail: " + message;
    }
    active := terminal->startbuffer(nil, 1, "Run · Test", image);
    waiting := terminal->startbuffer(nil, 2, "Run · Other", image);
    if (active == nil || waiting == nil) {
        raise "fail: opening independent run panes";
    }
    initial := request(active, Idedeskpane->FetchSource, "");
    typed := request(active, Idedeskpane->SubmitLine, "привет\n");
    eof := request(active, Idedeskpane->SubmitLine, "");
    if (initial.path != "Run · Test" || initial.revision != 1 || typed.status != Idecore->Ok || eof.status != Idecore->Ok) {
        raise "fail: run pane input";
    }
    transcript := initial.transfer;
    expected := "ready\nstderr\ngot привет\nEOF\n\n[Program output closed]\n";
    for (attempt := 0; attempt < 200 && len transcript < len expected; attempt++) {
        delta := request(active, Idedeskpane->TerminalDelta, "");
        transcript += delta.transfer;
        if (len transcript < len expected) {
            sys->sleep(10);
        }
    }
    other := request(waiting, Idedeskpane->FetchSource, "");
    if (transcript != expected || other.revision != 1 ||
        sys->open(path, Sys->OREAD) != nil || sys->open("/.ide-buffer.dis", Sys->OREAD) != nil) {
        raise "fail: stream separation or temporary artifact: " + transcript;
    }
    request(waiting, Idedeskpane->Shutdown, "");
    request(active, Idedeskpane->Shutdown, "");
    sys->print("PASS Limbo IDE console: stdin, stdout, stderr, EOF and independent panes\n");
}

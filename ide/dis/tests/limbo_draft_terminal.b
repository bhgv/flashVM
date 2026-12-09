# Copyright (c) 2026 bhgv
# EN: Exercise an in-memory Limbo run through the IDE terminal owner's protocol.
# RU: Проверить запуск Limbo из памяти через протокол терминала IDE.
implement DraftTerminal;
include "sys.m";
include "uibridge.m";
include "idecore.m";
include "idedeskpane.m";
include "idedebug.m";
include "ideterminal.m";

DraftTerminal: module { init: fn(); };


# EN: Send a request to the borrowed terminal and return its one acknowledgement.
# RU: Передать запрос заимствованному терминалу и вернуть его подтверждение.
request(pane: chan of Idedeskpane->Request, operation: int, text: string): Idedeskpane->Reply
{
    reply := chan of Idedeskpane->Reply;
    pane <-= Idedeskpane->Request(1, operation, text, nil, nil, reply);
    return <-reply;
}


# EN: Build a program without saving and verify stdout, stderr, UTF-8 input,
# EOF and cancellation via two independent run panes.
# RU: Собрать программу без сохранения и проверить stdout, stderr, ввод UTF-8,
# EOF и отмену через два независимых окна запуска.
init()
{
    sys := load Sys Sys->PATH;
    panes := load Idedeskpane Idedeskpane->PATH;
    terminal := load Ideterminal Ideterminal->PATH;
    source := "include \"sys.m\";\n\nsys := load Sys Sys->PATH;\n\nsys->print(\"ab12\\n\");\n" +
        "in := sys->fildes(0); b := array[128] of byte;\n" +
        "sys->fprint(sys->fildes(2), \"stderr\\n\");\n" +
        "for (;;) { n := sys->read(in, b, len b); if (n <= 0) { break; } sys->print(\"got %s\", string b[:n]); }\n" +
        "sys->print(\"EOF\\n\");\n";
    editor := panes->start(Idedeskpane->Editor, nil, source);
    label := ref Uibridge->Message;
    label.text = "Untitled1.b";
    reply := chan of Idedeskpane->Reply;
    editor <-= Idedeskpane->Request(1, Idedeskpane->Build, "run", label, nil, reply);
    built := <-reply;
    request(editor, Idedeskpane->Shutdown, "");
    if (built.status != Idecore->Ok || built.artifact == nil || built.path != nil || built.launchsource != source) {
        raise "fail: " + built.diagnostic;
    }
    active := terminal->startbuffer(nil, 1, "Run · Test", built.artifact);
    waiting := terminal->startbuffer(nil, 2, "Run · Other", built.artifact);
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
    expected := "ab12\nstderr\ngot привет\nEOF\n\n[Program output closed]\n";
    for (attempt := 0; attempt < 200 && len transcript < len expected; attempt++) {
        delta := request(active, Idedeskpane->TerminalDelta, "");
        transcript += delta.transfer;
        if (len transcript < len expected) {
            sys->sleep(10);
        }
    }
    other := request(waiting, Idedeskpane->FetchSource, "");
    if (transcript != expected || other.revision != 1 ||
        sys->open("/Untitled1.b", Sys->OREAD) != nil || sys->open("/.ide-buffer.dis", Sys->OREAD) != nil) {
        raise "fail: stream separation or temporary artifact: " + transcript;
    }
    request(waiting, Idedeskpane->Shutdown, "");
    request(active, Idedeskpane->Shutdown, "");
    sys->print("PASS Limbo IDE console: stdin, stdout, stderr, EOF and independent panes\n");
}

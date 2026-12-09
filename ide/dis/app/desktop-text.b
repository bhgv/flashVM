# Copyright (c) 2026 bhgv
# EN: Exchange source snapshots with the paired editor's AS I/O thread.
# RU: Обмен снимками исходника с потоком ввода-вывода редактора на AS.

PairedText: adt
{
    slot: int;       # One-based editor slot.
    instance: int;   # Slot generation, changed when the pane is replaced.
    revision: int;   # Exact Dis source revision for an update.
    anchor: int;     # Absolute scalar selection anchor.
    caret: int;      # Absolute scalar insertion point.
    source: string;  # Full copied text for an update.
    apply: int;      # Fetch, replace, select, submit shell input or save the named revision.
    reply: chan of Idedeskpane->Reply; # One reply releases the desktop owner.
};

textnamed: Styxnamed; # Immutable named-channel provider for this desktop.
RecordPort, RecordMessage: import textnamed;
TextPart: con 2048;    # Unicode scalars per named-channel source fragment.
TextParts: con 1024;   # Allows splitting at UTF-16 boundaries on the AS side.
SourceFetch, SourceReplace, SourceSelect, SourceSubmit, SourceSave: con iota; # Wire operations after decoding.


# EN: Receive one immutable string value on the borrowed blocking port.
# RU: Получить строку из заимствованного блокирующего порта.
textrecv(port: ref RecordPort): string
{
    pick value := port.recv() {
    Textval =>
        return value.value;
    * =>
        raise "invalid editor channel value";
    }
}


# EN: Send one immutable string value on the exchange task's port.
# RU: Отправить строку через порт задачи обмена.
textsend(port: ref RecordPort, text: string)
{
    port.send(ref RecordMessage.Textval(text));
}


# EN: Consume the fixed header and its parts. Publish only a complete source.
# RU: Прочитать фиксированный заголовок и все части. Выдать только полный исходник.
textrequest(codec: Uibridge, port: ref RecordPort, header: string): ref PairedText
{
    if (len header != 49 || (header[0] != 's' && header[0] != 'r' &&
        header[0] != 'p' && header[0] != 'e' && header[0] != 'a')) {
        return nil;
    }
    words := array[6] of int;
    bytes := array of byte header;
    for (i := 0; i < len words; i++) {
        (valid, word) := codec->parseword(bytes, 1 + 8*i);
        if (!valid || word < 0 || big word > big Sys->Maxint) {
            return nil;
        }
        words[i] = word;
    }
    count := words[5];
    if (count > TextParts) {
        return nil;
    }
    source := "";
    accepted := 1;
    for (i = 0; i < count; i++) {
        part := textrecv(port);
        if (len part > TextPart || len part > Idecore->MaxCharacters - len source) {
            accepted = 0;
        }
        if (accepted) {
            source += part;
        }
    }
    if (!accepted || (header[0] != 's' && header[0] != 'e' && count != 0)) {
        return nil;
    }
    operation := SourceFetch;
    case header[0] {
    's' =>
        operation = SourceReplace;
    'p' =>
        operation = SourceSelect;
    'e' =>
        operation = SourceSubmit;
    'a' =>
        operation = SourceSave;
    }
    return ref PairedText(words[0], words[1], words[2], words[3], words[4], source,
        operation, chan[1] of Idedeskpane->Reply);
}


# EN: Own the port and serialize source exchanges until Processctl retires it.
# RU: Владеть портом и упорядочивать обмен до остановки через Processctl.
textserve(codec: Uibridge, control: Processctl, commands: chan of ref PairedText, ready: chan of int)
{
    port: ref RecordPort;
    {
        port = textnamed->open("/ide-source");
    } exception {
        * => ready <-= 0; return;
    }
    ready <-= control->pid();
    for (;;) {
        job := textrequest(codec, port, textrecv(port));
        if (job == nil) {
            textsend(port, "!");
            continue;
        }
        commands <-= job;
        result := <-job.reply;
        if (result.status != Idecore->Ok) {
            detail := "";
            if (job.apply == SourceSave) {
                detail = result.diagnostic;
            }
            textsend(port, "!" + detail);
            continue;
        }
        parts := (len result.transfer + TextPart - 1) / TextPart;
        textsend(port, "k" + codec->hexword(result.revision) + codec->hexword(result.saved) +
            codec->hexword(result.anchor) + codec->hexword(result.caret) + codec->hexword(parts));
        for (first := 0; first < len result.transfer; first += TextPart) {
            last := first + TextPart;
            if (last > len result.transfer) {
                last = len result.transfer;
            }
            textsend(port, result.transfer[first:last]);
        }
    }
}


# EN: Start the independently cancellable editor exchange and return its PID.
# RU: Запустить отдельно отменяемый обмен редакторов и вернуть его PID.
starttext(codec: Uibridge, control: Processctl): (chan of ref PairedText, int)
{
    textnamed = load Styxnamed Styxnamed->PATH;
    if (textnamed == nil || control == nil) {
        raise "fail: paired editor channel module";
    }
    textnamed->init();
    commands := chan of ref PairedText;
    ready := chan of int;
    spawn textserve(codec, control, commands, ready);
    pid := <-ready;
    if (pid == 0) {
        raise "fail: open paired editor channel";
    }
    return (commands, pid);
}


# EN: Validate a request against the live slot, then use its ordinary pane channel.
# RU: Сверить запрос с живым слотом и использовать штатный канал его панели.
textcommand(job: ref PairedText, desktop: ref DesktopState)
{
    windows := desktop.windows;
    identity := desktop.textids;
    loaded := desktop.textloaded;
    slot := job.slot - 1;
    result: Idedeskpane->Reply;
    result.status = Idecore->Conflict;
    if (slot >= 0 && slot < len windows && identity[slot] == job.instance && windows[slot] != nil) {
        if (job.apply == SourceSave && loaded[slot] == job.instance) {
            if (desktop.debugrebuilding) {
                result.diagnostic = "Wait for the current rebuild before applying another edit.";
            } else if (desktop.localdebug != nil && desktop.debugattached && windows[slot] == desktop.localeditor) {
                result = applylocaldebug(desktop, job.revision);
            } else {
                path := panecall(windows[slot], Idedeskpane->FetchSource, "", nil).path;
                (readstatus, before) := desktop.files->read(desktop.sys, path, Idefileops->MaxBytes);
                event := ref Uibridge->Message(Uibridge->Request, 0, 0, job.revision, 0, 0, "");
                result = panecall(windows[slot], Idedeskpane->SaveRevision, "", event);
                if (result.status == Idecore->Ok) {
                    remembersaved(desktop, result.path);
                    if (desktop.debugattached && desktop.localdebug == nil && readstatus == Idefileops->Ok) {
                        edits := desktop.debugedits;
                        for (; edits != nil && (hd edits).path != result.path; edits = tl edits) {
                        }
                        if (edits == nil) {
                            desktop.debugedits = ref Idedebug->Edit(result.path, before, nil) :: desktop.debugedits;
                        }
                    }
                }
            }
        } else if (job.apply == SourceSubmit && loaded[slot] == job.instance) {
            result = panecall(windows[slot], Idedeskpane->SubmitLine, job.source, nil);
        } else if (job.apply == SourceReplace || job.apply == SourceSelect) {
            event := ref Uibridge->Message(Uibridge->Request, 0, job.apply, job.revision, job.anchor, job.caret, "");
            result = panecall(windows[slot], Idedeskpane->SyncSource, job.source, event);
        } else if (job.apply == SourceFetch) {
            result = panecall(windows[slot], Idedeskpane->FetchSource, "", nil);
            if (result.status == Idecore->Ok) {
                loaded[slot] = job.instance;
            }
        }
    }
    job.reply <-= result;
}


# EN: Send the identity and source revision for a staged editor pane.
# RU: Передать идентичность и ревизию исходника подготовленной панели редактора.
textmetadata(codec: Uibridge, output: chan of array of byte, ticket, slot: int,
             owner: chan of Idedeskpane->Request, previous: array of chan of Idedeskpane->Request,
             identity: array of int, snapshot: Idedeskpane->Reply, active: int, draft: string)
{
    index := slot - 1;
    if (previous[index] != owner) {
        previous[index] = owner;
        identity[index]++;
    }
    if (snapshot.kind == Idedeskpane->Terminal) {
        send(codec, output, Idedesktop->TerminalView, ticket, slot, identity[index], codec->hexword(active == slot));
        return;
    }
    if (snapshot.kind == Idedeskpane->Vector) {
        send(codec, output, Idedesktop->VectorView, ticket, slot, snapshot.revision,
            codec->hexword(identity[index]) + codec->hexword(snapshot.saved) + codec->hexword(active == slot));
        return;
    }
    language := "";
    name := snapshot.path;
    if (name == "") {
        name = draft;
    }
    extension := domains->suffix(name);
    if (name == "" || extension == ".b" || extension == ".bs" || extension == ".m") {
        language = "limbo";
    }
    if (extension == ".as") {
        language = "as2";
    }
    if (extension == ".as1" || extension == ".as2" || extension == ".as3") {
        language = extension[1:];
    }
    send(codec, output, Idedesktop->SourceView, ticket, slot, snapshot.revision,
        codec->hexword(identity[index]) + codec->hexword(snapshot.saved) +
        codec->hexword(active == slot) + codec->hexword(snapshot.rangefirst) +
        codec->hexword(snapshot.rangelast) + language + "\n" + snapshot.path);
}


# EN: Publish a bounded output delta for a live terminal. The first fragment
# may replace the retained tail. No layout ticket or scene is changed.
# RU: Передать порцию вывода. Первая часть может заменить сохранённый хвост.
# Билет компоновки и снимок при этом не меняются.
terminaloutput(codec: Uibridge, output: chan of array of byte, slot, generation: int, owner: chan of Idedeskpane->Request)
{
    delta := panecall(owner, Idedeskpane->TerminalDelta, "", nil);
    if (delta.status != Idecore->Ok) {
        return;
    }
    flags := delta.revision;
    if (delta.transfer == "") {
        send(codec, output, Idedesktop->TerminalOutput, generation, slot, flags, "");
    }
    limit := Uibridge->MaxText / 4;
    for (first := 0; first < len delta.transfer; first += limit) {
        last := first + limit;
        if (last > len delta.transfer) {
            last = len delta.transfer;
        }
        send(codec, output, Idedesktop->TerminalOutput, generation, slot, flags, delta.transfer[first:last]);
        flags &= 1;
    }
}
